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
PUB_DEVICE_NAME=""
SUB_DEVICE_NAME=""

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -d|--domain)
            DOMAIN_ID="$2"
            shift 2
            ;;
        --pub-name)
            PUB_DEVICE_NAME="$2"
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
            echo "  --pub-name NAME              Publisher device participant name (required)"
            echo "  --sub-name NAME              Subscriber device participant name (required)"
            echo "  -h, --help                   Show this help"
            echo ""
            echo "Note: Publisher and subscriber cannot share the same DEVICE_NAME"
            echo ""
            echo "Examples:"
            echo "  ./generate_device_certs.sh --pub-name publisher_arm --sub-name subscriber_arm"
            echo "  ./generate_device_certs.sh -d 100 --pub-name pub_device --sub-name sub_device"
            exit 0
            ;;
        *)
            echo "Unknown option: $1"
            echo "Use -h for help"
            exit 1
            ;;
    esac
done

# Check if both device names are provided
if [ -z "$PUB_DEVICE_NAME" ]; then
    echo "ERROR: Publisher device name is required (--pub-name)"
    echo "Usage: $0 --pub-name <publisher_name> --sub-name <subscriber_name>"
    exit 1
fi

if [ -z "$SUB_DEVICE_NAME" ]; then
    echo "ERROR: Subscriber device name is required (--sub-name)"
    echo "Usage: $0 --pub-name <publisher_name> --sub-name <subscriber_name>"
    exit 1
fi

# Verify publisher and subscriber have different names
if [ "$PUB_DEVICE_NAME" = "$SUB_DEVICE_NAME" ]; then
    echo "ERROR: Publisher and subscriber cannot share the same device name: $PUB_DEVICE_NAME"
    echo "Please use different names for publisher and subscriber"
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

# Ensure NOT_AFTER is before 2038 for 32-bit systems
# MAX_EPOCH=2147483647
# FUTURE_EPOCH=$(date -u -d "${NOT_AFTER}" +%s 2>/dev/null)
# if [ $FUTURE_EPOCH -gt $MAX_EPOCH ]; then
#     NOT_AFTER="2037-12-31T23:59:59"
# fi

echo "================================================="
echo "Generating Device Certificates"
echo "================================================="
echo "Publisher Device Name: ${PUB_DEVICE_NAME}"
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
echo "[1/6] Setting up shared CA certificates..."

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
# 2. Generate publisher certificate
####################################################
echo "[2/6] Publisher cert for device: ${PUB_DEVICE_NAME}..."

$OPENSSL_CMD genrsa -out publisher_part_private_key.pem 2048

$OPENSSL_CMD req -new \
    -key publisher_part_private_key.pem \
    -out publisher_part.csr \
    -subj "/C=US/ST=California/L=Orange/O=RLH/OU=Security PKI/CN=${PUB_DEVICE_NAME}/emailAddress=security@fiberopticlink.com"

$OPENSSL_CMD x509 -req \
    -in publisher_part.csr \
    -CA identity_ca_cert.pem \
    -CAkey "$IDENTITY_CA_KEY" \
    -CAcreateserial \
    -out publisher_part_cert.pem \
    -days $((YEARS_VALID * 365)) \
    -sha256

# Extract the exact subject name
PUBLISHER_SUBJECT=$($OPENSSL_CMD x509 -in publisher_part_cert.pem -noout -subject | sed 's/^subject=//')
echo "✓ Publisher subject: ${PUBLISHER_SUBJECT}"

####################################################
# 3. Generate subscriber certificate
####################################################
echo "[3/6] Subscriber cert for device: ${SUB_DEVICE_NAME}..."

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
# 4. Generate Governance XML (if not exists)
####################################################
echo "[4/6] Generating Governance XML for domain ${DOMAIN_ID}..."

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
# 5. Sign Governance (if not already signed)
####################################################
echo "[5/6] Signing governance with Permissions CA..."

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
# 6. Generate and sign permissions
####################################################
echo "[6/6] Generating and signing permissions..."

# Publisher permissions
cat > permissions_publisher.xml <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<dds xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"
     xsi:noNamespaceSchemaLocation="http://www.omg.org/spec/DDS-SECURITY/20170901/omg_shared_ca_permissions.xsd">
  <permissions>
    <grant name="PublisherGrant">
      <subject_name>${PUBLISHER_SUBJECT}</subject_name>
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
    -in permissions_publisher.xml \
    -text -out permissions_publisher_signed.p7s \
    -signer permissions_ca_cert.pem \
    -inkey "$PERMISSIONS_CA_KEY"

# Subscriber permissions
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

echo "✓ Permissions signed"

####################################################
# Verify
####################################################
echo ""
echo "Verifying signatures..."

$OPENSSL_CMD smime -verify -in governance_signed.p7s -signer permissions_ca_cert.pem -out /dev/null 2>&1 && echo "✓ Governance signature verified" || echo "✗ Governance signature verification failed"
$OPENSSL_CMD smime -verify -in permissions_publisher_signed.p7s -signer permissions_ca_cert.pem -out /dev/null 2>&1 && echo "✓ Publisher permissions signature verified" || echo "✗ Publisher permissions signature verification failed"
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
# DONE
####################################################
echo ""
echo "================================================="
echo "Certificates Generated Successfully"
echo "================================================="
echo "Output directory: ${OUTPUT_DIR}/"
echo ""
echo "Publisher Subject (${PUB_DEVICE_NAME}): ${PUBLISHER_SUBJECT}"
echo "Subscriber Subject (${SUB_DEVICE_NAME}): ${SUBSCRIBER_SUBJECT}"
echo ""
echo "Files generated:"
echo "  - publisher_part_cert.pem (for ${PUB_DEVICE_NAME})"
echo "  - publisher_part_private_key.pem (for ${PUB_DEVICE_NAME})"
echo "  - permissions_publisher_signed.p7s (for ${PUB_DEVICE_NAME})"
echo "  - subscriber_part_cert.pem (for ${SUB_DEVICE_NAME})"
echo "  - subscriber_part_private_key.pem (for ${SUB_DEVICE_NAME})"
echo "  - permissions_subscriber_signed.p7s (for ${SUB_DEVICE_NAME})"
echo ""
echo "Shared files:"
echo "  - identity_ca_cert.pem"
echo "  - permissions_ca_cert.pem"
echo "  - governance_signed.p7s"
echo ""
echo "================================================="