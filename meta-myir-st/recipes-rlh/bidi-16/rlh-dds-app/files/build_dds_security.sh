#!/bin/bash
set -e

# Use your custom OpenSSL 1.1.1
OPENSSL_CMD="/usr/local/openssl-1.1.1/bin/openssl"

# Verify OpenSSL version
echo "Using: $($OPENSSL_CMD version)"

OUT_DIR="certs"

echo "================================================="
echo "Generating OpenDDS DDS Security Suite in: $OUT_DIR"
echo "================================================="

rm -rf "$OUT_DIR"
mkdir -p "$OUT_DIR"

cd "$OUT_DIR"

####################################################
# 1. Identity CA
####################################################
echo "[1/8] Identity CA..."

$OPENSSL_CMD genrsa -out identity_ca_private_key.pem 2048

cat > identity_ca_openssl.cnf <<EOF
[ req ]
prompt = no
distinguished_name = dn
x509_extensions = v3_ca

[ dn ]
C=US
ST=California
L=Orange
O=RLH
OU=Security PKI
CN=Identity CA
emailAddress=security@fiberopticlink.com

[ v3_ca ]
basicConstraints = critical,CA:true
keyUsage = critical,keyCertSign,cRLSign,digitalSignature
subjectKeyIdentifier = hash
authorityKeyIdentifier = keyid:always,issuer
EOF

$OPENSSL_CMD req -x509 -new -nodes \
  -key identity_ca_private_key.pem \
  -days 36500 \
  -out identity_ca_cert.pem \
  -config identity_ca_openssl.cnf

####################################################
# 2. Permissions CA
####################################################
echo "[2/8] Permissions CA..."

$OPENSSL_CMD genrsa -out permissions_ca_private_key.pem 2048

$OPENSSL_CMD req -x509 -new -nodes \
  -key permissions_ca_private_key.pem \
  -days 36500 \
  -out permissions_ca_cert.pem \
  -subj "/C=US/ST=California/L=Orange/O=RLH/OU=Security PKI/CN=Permissions CA/emailAddress=security@fiberopticlink.com"

####################################################
# 3. Publisher certificate
####################################################
echo "[3/8] Publisher cert..."

$OPENSSL_CMD genrsa -out publisher_part_private_key.pem 2048

$OPENSSL_CMD req -new \
  -key publisher_part_private_key.pem \
  -out publisher_part.csr \
  -subj "/C=US/ST=California/L=Orange/O=RLH/OU=Security PKI/CN=publisher_part/emailAddress=security@fiberopticlink.com"

$OPENSSL_CMD x509 -req \
  -in publisher_part.csr \
  -CA identity_ca_cert.pem \
  -CAkey identity_ca_private_key.pem \
  -CAcreateserial \
  -out publisher_part_cert.pem \
  -days 36500 \
  -sha256

####################################################
# 4. Subscriber certificate
####################################################
echo "[4/8] Subscriber cert..."

$OPENSSL_CMD genrsa -out subscriber_part_private_key.pem 2048

$OPENSSL_CMD req -new \
  -key subscriber_part_private_key.pem \
  -out subscriber_part.csr \
  -subj "/C=US/ST=California/L=Orange/O=RLH/OU=Security PKI/CN=subscriber_part/emailAddress=security@fiberopticlink.com"

$OPENSSL_CMD x509 -req \
  -in subscriber_part.csr \
  -CA identity_ca_cert.pem \
  -CAkey identity_ca_private_key.pem \
  -CAcreateserial \
  -out subscriber_part_cert.pem \
  -days 36500 \
  -sha256

####################################################
# 5. Governance XML
####################################################
echo "[5/8] Governance XML..."

cat > governance.xml <<'EOF'
<dds xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance">
  <domain_access_rules>
    <domain_rule>
      <domains>
        <id>42</id>
      </domains>

      <allow_unauthenticated_participants>false</allow_unauthenticated_participants>
      <enable_join_access_control>true</enable_join_access_control>

      <discovery_protection_kind>NONE</discovery_protection_kind>
      <liveliness_protection_kind>NONE</liveliness_protection_kind>
      <rtps_protection_kind>NONE</rtps_protection_kind>

      <topic_access_rules>
        <topic_rule>
          <topic_expression>*</topic_expression>
          <enable_read_access_control>true</enable_read_access_control>
          <enable_write_access_control>true</enable_write_access_control>
          <metadata_protection_kind>NONE</metadata_protection_kind>
          <data_protection_kind>NONE</data_protection_kind>
        </topic_rule>
      </topic_access_rules>

    </domain_rule>
  </domain_access_rules>
</dds>
EOF

####################################################
# 6. Governance signing (Using Permissions CA)
####################################################
echo "[6/8] Signing governance with Permissions CA..."

$OPENSSL_CMD smime -sign \
  -in governance.xml \
  -signer permissions_ca_cert.pem \
  -inkey permissions_ca_private_key.pem \
  -out governance_signed.p7s \
  -outform DER \
  -nodetach

####################################################
# 7. Permissions XML
####################################################
echo "[7/8] Permissions XML..."

cat > permissions_publisher.xml <<'EOF'
<dds xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance">
  <permissions>
    <grant name="publisher_part">
      <subject_name>CN=publisher_part,OU=Security PKI,O=RLH,L=Orange,ST=California,C=US,emailAddress=security@fiberopticlink.com</subject_name>

      <validity>
        <not_before>2024-01-01T00:00:00</not_before>
        <not_after>2124-01-01T00:00:00</not_after>
      </validity>

      <allow_rule>
        <domains><id>42</id></domains>

        <publish>
          <topics><topic>*</topic></topics>
        </publish>

        <subscribe>
          <topics><topic>*</topic></topics>
        </subscribe>
      </allow_rule>

      <default>DENY</default>
    </grant>
  </permissions>
</dds>
EOF

####################################################
# 8. Permissions signing (Using Permissions CA)
####################################################
echo "[8/8] Signing permissions with Permissions CA..."

$OPENSSL_CMD smime -sign \
  -in permissions_publisher.xml \
  -signer permissions_ca_cert.pem \
  -inkey permissions_ca_private_key.pem \
  -out permissions_publisher_signed.p7s \
  -outform DER \
  -nodetach

####################################################
# Verification
####################################################
echo ""
echo "Verifying signatures..."

$OPENSSL_CMD smime -verify \
  -in governance_signed.p7s \
  -CAfile permissions_ca_cert.pem \
  -inform DER \
  -out /dev/null 2>&1

if [ $? -eq 0 ]; then
    echo "✓ Governance signature verified"
else
    echo "⚠ Governance signature verification failed"
fi

$OPENSSL_CMD smime -verify \
  -in permissions_publisher_signed.p7s \
  -CAfile permissions_ca_cert.pem \
  -inform DER \
  -out /dev/null 2>&1

if [ $? -eq 0 ]; then
    echo "✓ Permissions signature verified"
else
    echo "⚠ Permissions signature verification failed"
fi

####################################################
# DONE
####################################################
echo ""
echo "================================================="
echo "DDS Security PKI GENERATED SUCCESSFULLY"
echo "Output directory: $OUT_DIR/"
echo "Using: $($OPENSSL_CMD version)"
echo "================================================="
echo ""
echo "Files generated:"
ls -la *.pem *.p7s *.xml 2>/dev/null
echo ""
echo "================================================="