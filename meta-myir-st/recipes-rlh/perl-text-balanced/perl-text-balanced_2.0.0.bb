# File: recipes-perl/perl-text-balanced/perl-text-balanced_2.03.bb

SUMMARY = "Text::Balanced - extract delimited text sequences from strings"
DESCRIPTION = "Text::Balanced provides a framework for extracting delimited text sequences from strings"
SECTION = "libs"
LICENSE = "Artistic-1.0 | GPL-1.0+"
LIC_FILES_CHKSUM = "file://README;md5=23d39b68ef354010546b0651f7200404"

SRC_URI = "https://cpan.metacpan.org/authors/id/D/DC/DCONWAY/Text-Balanced-v2.0.0.tar.gz"
SRC_URI[md5sum] = "dfb395067cd332056e9c893f9b854f58"
SRC_URI[sha256sum] = "f2b09b236bf86bc516004a4d92d005d3cfa5aa1069c7cb1348c08bcd949f6156"

inherit cpan

S = "${WORKDIR}/Text-Balanced-v2.0.0"

RDEPENDS_${PN} = "perl"

