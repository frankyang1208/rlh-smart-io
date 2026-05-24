#!/bin/bash
set -e

OPENSSL_CMD="openssl"

# Verify OpenSSL version
echo "Using: $($OPENSSL_CMD version)"

# Get the script directory
SCRIPT_DIR="/etc/ssl/dds/certs/default"

# Fixed values
YEARS_VALID=10
OUTPUT_DIR="/etc/ssl/dds/certs"
DOMAIN_ID="42"
SUB_DEVICE_NAME=""

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -d|--domain)
            DOMAIN_ID="$2"
            shift 2
            ;;
        --sub-name)
            SUB_DEVICE_NAME="$2"
            shift 2
            ;;
        -h|--help)
            echo "Usage: $0 [OPTIONS]"
            echo "Options:"
            echo "  -d, --domain DOMAIN_ID       DDS domain ID (default: 42)"
            echo "  --sub-name NAME              Subscriber device participant name (required)"
            echo "  -h, --help                   Show this help"
            echo ""
            echo "Example:"
            echo "  ./generate_subscriber_certs.sh --sub-name subscriber_arm"
            echo "  ./generate_subscriber_certs.sh -d 100 --sub-name sub_device"
            exit 0
            ;;
        *)
            echo "Unknown option: $1"
            echo "Use -h for help"
            exit 1
            ;;
    esac
done

# Check if subscriber name is provided
if [ -z "$SUB_DEVICE_NAME" ]; then
    echo "ERROR: Subscriber device name is required (--sub-name)"
    echo "Usage: $0 --sub-name <subscriber_name>"
    exit 1
fi

# Paths to shared CA certificates
CA_DIR=$SCRIPT_DIR
IDENTITY_CA="${CA_DIR}/identity_ca_cert.pem"
IDENTITY_CA_KEY="${CA_DIR}/identity_ca_private_key.pem"
PERMISSIONS_CA="${CA_DIR}/permissions_ca_cert.pem"
PERMISSIONS_CA_KEY="${CA_DIR}/permissions_ca_private_key.pem"

# Check if CA certificates exist
if [ ! -f "$IDENTITY_CA" ]; then
    echo "ERROR: Identity CA certificate not found at $IDENTITY_CA"
    echo "Please ensure the shared CA certificates exist in certs/ca/"
    exit 1
fi

if [ ! -f "$IDENTITY_CA_KEY" ]; then
    echo "ERROR: Identity CA private key not found at $IDENTITY_CA_KEY"
    exit 1
fi

if [ ! -f "$PERMISSIONS_CA" ]; then
    echo "ERROR: Permissions CA certificate not found at $PERMISSIONS_CA"
    exit 1
fi

if [ ! -f "$PERMISSIONS_CA_KEY" ]; then
    echo "ERROR: Permissions CA private key not found at $PERMISSIONS_CA_KEY"
    exit 1
fi

# Calculate dates (10 years validity)
NOT_BEFORE=$(date -u +"%Y-%m-%dT%H:%M:%S")
NOT_AFTER=$(date -u -d "+${YEARS_VALID} years" +"%Y-%m-%dT%H:%M:%S" 2>/dev/null)

if [ $? -ne 0 ]; then
    CURRENT_EPOCH=$(date -u +%s)
    YEARS_SECONDS=$((YEARS_VALID * 365 * 24 * 3600))
    FUTURE_EPOCH=$((CURRENT_EPOCH + YEARS_SECONDS))
    NOT_AFTER=$(date -u -d "@${FUTURE_EPOCH}" +"%Y-%m-%dT%H:%M:%S" 2>/dev/null)
fi

echo "================================================="
echo "Generating Subscriber Certificates"
echo "================================================="
echo "Subscriber Device Name: ${SUB_DEVICE_NAME}"
echo "Domain ID: ${DOMAIN_ID}"
echo "Validity: ${YEARS_VALID} years (until ${NOT_AFTER})"
echo "Output Directory: ${OUTPUT_DIR}"
echo "================================================="

# Create output directory
mkdir -p "$OUTPUT_DIR"
cd "$OUTPUT_DIR"

####################################################
# 1. Copy shared CA certificates (if not already there)
####################################################
echo "[1/5] Setting up shared CA certificates..."

if [ ! -f "identity_ca_cert.pem" ]; then
    cp "$IDENTITY_CA" identity_ca_cert.pem
    echo "✓ Copied identity_ca_cert.pem"
else
    echo "✓ identity_ca_cert.pem already exists"
fi

if [ ! -f "permissions_ca_cert.pem" ]; then
    cp "$PERMISSIONS_CA" permissions_ca_cert.pem
    echo "✓ Copied permissions_ca_cert.pem"
else
    echo "✓ permissions_ca_cert.pem already exists"
fi

####################################################
# 2. Generate subscriber certificate
####################################################
echo "[2/5] Subscriber cert for device: ${SUB_DEVICE_NAME}..."

$OPENSSL_CMD genrsa -out subscriber_part_private_key.pem 2048

$OPENSSL_CMD req -new \
    -key subscriber_part_private_key.pem \
    -out subscriber_part.csr \
    -subj "/C=US/ST=California/L=Orange/O=RLH/OU=Security PKI/CN=${SUB_DEVICE_NAME}/emailAddress=security@fiberopticlink.com"

$OPENSSL_CMD x509 -req \
    -in subscriber_part.csr \
    -CA identity_ca_cert.pem \
    -CAkey "$IDENTITY_CA_KEY" \
    -CAcreateserial \
    -out subscriber_part_cert.pem \
    -days $((YEARS_VALID * 365)) \
    -sha256

# Extract the exact subject name
SUBSCRIBER_SUBJECT=$($OPENSSL_CMD x509 -in subscriber_part_cert.pem -noout -subject | sed 's/^subject=//')
echo "✓ Subscriber subject: ${SUBSCRIBER_SUBJECT}"

####################################################
# 3. Generate Governance XML (if not exists)
####################################################
echo "[3/5] Generating Governance XML for domain ${DOMAIN_ID}..."

if [ ! -f "governance.xml" ]; then
    cat > governance.xml <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<dds xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"
     xsi:noNamespaceSchemaLocation="http://www.omg.org/spec/DDS-SECURITY/20170901/omg_shared_ca_permissions.xsd">
  <domain_access_rules>
    <domain_rule>
      <domains>
        <id>${DOMAIN_ID}</id>
      </domains>
      <allow_unauthenticated_participants>false</allow_unauthenticated_participants>
      <enable_join_access_control>true</enable_join_access_control>
      <discovery_protection_kind>NONE</discovery_protection_kind>
      <liveliness_protection_kind>NONE</liveliness_protection_kind>
      <rtps_protection_kind>NONE</rtps_protection_kind>
      <topic_access_rules>
        <topic_rule>
          <topic_expression>*</topic_expression>
          <enable_discovery_protection>false</enable_discovery_protection>
          <enable_liveliness_protection>false</enable_liveliness_protection>
          <enable_read_access_control>false</enable_read_access_control>
          <enable_write_access_control>false</enable_write_access_control>
          <metadata_protection_kind>NONE</metadata_protection_kind>
          <data_protection_kind>NONE</data_protection_kind>
        </topic_rule>
      </topic_access_rules>
    </domain_rule>
  </domain_access_rules>
</dds>
EOF
    echo "✓ governance.xml created"
else
    echo "✓ governance.xml already exists"
fi

####################################################
# 4. Sign Governance (if not already signed)
####################################################
echo "[4/5] Signing governance with Permissions CA..."

if [ ! -f "governance_signed.p7s" ]; then
    $OPENSSL_CMD smime -sign \
        -in governance.xml \
        -text -out governance_signed.p7s \
        -signer permissions_ca_cert.pem \
        -inkey "$PERMISSIONS_CA_KEY"
    echo "✓ governance_signed.p7s created"
else
    echo "✓ governance_signed.p7s already exists"
fi

####################################################
# 5. Generate and sign subscriber permissions
####################################################
echo "[5/5] Generating and signing subscriber permissions..."

# Subscriber permissions XML (kept for reference)
cat > permissions_subscriber.xml <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<dds xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"
     xsi:noNamespaceSchemaLocation="http://www.omg.org/spec/DDS-SECURITY/20170901/omg_shared_ca_permissions.xsd">
  <permissions>
    <grant name="SubscriberGrant">
      <subject_name>${SUBSCRIBER_SUBJECT}</subject_name>
      <validity>
        <not_before>${NOT_BEFORE}</not_before>
        <not_after>${NOT_AFTER}</not_after>
      </validity>
      <allow_rule>
        <domains>
          <id>${DOMAIN_ID}</id>
        </domains>
        <publish>
          <topics>
            <topic>*</topic>
          </topics>
        </publish>
        <subscribe>
          <topics>
            <topic>*</topic>
          </topics>
        </subscribe>
      </allow_rule>
      <default>DENY</default>
    </grant>
  </permissions>
</dds>
EOF

$OPENSSL_CMD smime -sign \
    -in permissions_subscriber.xml \
    -text -out permissions_subscriber_signed.p7s \
    -signer permissions_ca_cert.pem \
    -inkey "$PERMISSIONS_CA_KEY"

echo "✓ Subscriber permissions signed"
echo "✓ permissions_subscriber.xml saved for reference"

####################################################
# Verify signatures
####################################################
echo ""
echo "Verifying signatures..."

$OPENSSL_CMD smime -verify -in governance_signed.p7s -signer permissions_ca_cert.pem -out /dev/null 2>&1 && echo "✓ Governance signature verified" || echo "✗ Governance signature verification failed"
$OPENSSL_CMD smime -verify -in permissions_subscriber_signed.p7s -signer permissions_ca_cert.pem -out /dev/null 2>&1 && echo "✓ Subscriber permissions signature verified" || echo "✗ Subscriber permissions signature verification failed"

####################################################
# Set permissions for web server
####################################################
echo ""
echo "Setting file permissions..."
chmod 644 ${OUTPUT_DIR}/*.pem ${OUTPUT_DIR}/*.crt ${OUTPUT_DIR}/*.key ${OUTPUT_DIR}/*.p7s ${OUTPUT_DIR}/*.xml 2>/dev/null || true
chmod 755 ${OUTPUT_DIR}
echo "✓ Permissions set (files: 644, directory: 755)"

####################################################
# Clean up temporary CSR files only (keep XML files)
####################################################
echo ""
echo "Cleaning up temporary files..."
rm -f subscriber_part.csr 2>/dev/null || true
echo "✓ Temporary CSR files removed"
echo "✓ XML files (governance.xml, permissions_subscriber.xml) kept for reference"

####################################################
# DONE
####################################################
echo ""
echo "================================================="
echo "Subscriber Certificates Generated Successfully"
echo "================================================="
echo "Output directory: ${OUTPUT_DIR}/"
echo ""
echo "Subscriber Subject (${SUB_DEVICE_NAME}): ${SUBSCRIBER_SUBJECT}"
echo ""
echo "Files generated for subscriber:"
echo "  - subscriber_part_cert.pem"
echo "  - subscriber_part_private_key.pem"
echo "  - permissions_subscriber_signed.p7s"
echo "  - permissions_subscriber.xml (kept for reference)"
echo ""
echo "Shared files:"
echo "  - identity_ca_cert.pem"
echo "  - permissions_ca_cert.pem"
echo "  - governance_signed.p7s"
echo "  - governance.xml (kept for reference)"
echo ""
echo "================================================="