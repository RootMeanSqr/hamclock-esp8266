/* public half of the key that signs network updates, see OTAupdate.cpp.
 * N.B. clocks only accept updates signed by the matching private key. Changing this strands every clock already
 *   running an older version until it is flashed over USB.
 */

#ifndef _OTA_PUBKEY_H
#define _OTA_PUBKEY_H

static const char ota_pubkey[] PROGMEM = R"KEY(
-----BEGIN PUBLIC KEY-----
MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEA6OHooxbPw/ahOSCUfnmf
+oRkBefPsQU7CACD7p2YK+bKxdbVgNhoD5YNA8ITTGVCD8hirmFbs8YNo+skxfI5
1tgw5Fx1FdZTKpEkVHPTaW1u+hjHqFhDQ3lAaWjqNA/YYtDNv4DF3JTXN9u6Uevc
uGSwuOsb6oXeTiO0hxbfblzTnpiuOQO5gG5kxS3p8F+1ol09mKdu/rfnf/pzO/RM
uFPeuIkUN/lcohFPerHR6aMFopKItFeNhMTf17wK+yJJyqt1BLkxYvDRnzGOWJrI
ZKRlPxfPi//PbK9HuKyaYAkTxrl4e/UKAJnYEkCF2Ol2NhaPXBGoAGq4Sv4rPz3s
yQIDAQAB
-----END PUBLIC KEY-----
)KEY";

#endif // _OTA_PUBKEY_H
