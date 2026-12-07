/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef FILE_JOSE_HPP_SEEN
#define FILE_JOSE_HPP_SEEN

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace oai::sepp::app {

class jose {
public:
  static std::string base64url_encode(const unsigned char *input,
                                      size_t length);
  static std::string base64url_encode(const std::string &input);
  static std::string base64url_decode(const std::string &input);

  /*
   * Derive an N32-f message key from the N32-f master key with
   * HKDF-SHA256, bound to the N32-f context and to the message direction
   * @param [const std::vector<uint8_t> &] master_key: N32-f master key
   * @param [const std::string &] context_id: N32-f context ID (salt)
   * @param [const std::string &] label: usage of the key (info)
   * @param [std::vector<uint8_t> &] out_key: AES-128-GCM key
   */
  static bool derive_n32f_key(const std::vector<uint8_t> &master_key,
                              const std::string &context_id,
                              const std::string &label,
                              std::vector<uint8_t> &out_key);

  /*
   * JWE with AES-128-GCM (RFC 7516 flattened serialization): the protected
   * header and the aad are both integrity protected, the additional
   * authenticated data being BASE64URL(protected) || '.' || BASE64URL(aad)
   */
  static bool apply_jwe_encryption(const std::string &plaintext,
                                   const std::string &protected_b64,
                                   const std::string &aad_b64,
                                   const std::vector<uint8_t> &key,
                                   std::string &out_iv_b64,
                                   std::string &out_ciphertext_b64,
                                   std::string &out_tag_b64);

  static bool decrypt_jwe_payload(const std::string &ciphertext_b64,
                                  const std::string &protected_b64,
                                  const std::string &aad_b64,
                                  const std::string &iv_b64,
                                  const std::string &tag_b64,
                                  const std::vector<uint8_t> &key,
                                  std::string &out_plaintext);
};

} // namespace oai::sepp::app

#endif /* FILE_JOSE_HPP_SEEN */