/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef FILE_SEPP_N32F_FORWARD_HPP_SEEN
#define FILE_SEPP_N32F_FORWARD_HPP_SEEN

#pragma once

#include "FlatJweJson.h"
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

namespace oai::sepp::app {

// Struct representing the unencapsulated HTTP request to be forwarded
struct nf_http_request {
  std::string method;
  std::string path;
  std::string authority;
  std::string body;
  std::string mcc;
  std::string mnc;
  std::unordered_map<std::string, std::string> headers;
};

// Struct representing the response received from target local NF
struct nf_http_response {
  int status_code{200};
  std::string body;
  std::unordered_map<std::string, std::string> headers;
};

class sepp_n32f_forward {
  friend class sepp_app;

public:
  using nf_forward_callback =
      std::function<bool(const nf_http_request &, nf_http_response &)>;

  sepp_n32f_forward() = default;
  ~sepp_n32f_forward() = default;

  /*
   * Establish the N32-f context negotiated on N32-c: the keys protecting the
   * N32-f messages are derived from the master key of the peer SEPP
   * @param [const std::string &] context_id: N32-f context ID
   * @param [const std::vector<uint8_t> &] master_key: N32-f master key
   * @return false when no key could be derived; N32-f is then not served
   */
  bool establish_context(const std::string &context_id,
                         const std::vector<uint8_t> &master_key);
  void clear_context();
  [[nodiscard]] bool is_context_established() const {
    return !m_n32f_context_id.empty() && !m_request_key.empty() &&
           !m_response_key.empty();
  }

  void set_selected_sec_capability(std::string sec_cap) {
    m_security_capability = std::move(sec_cap);
  }

  [[nodiscard]] std::string get_selected_sec_capability() const {
    return m_security_capability;
  }

  void set_local_nrf_uri(std::string uri) { m_local_nrf_uri = std::move(uri); }

  void register_nf_forward_callback(nf_forward_callback cb) {
    m_nf_forward_cb = std::move(cb);
  }

  bool handle_n32f_forward(
      const nlohmann::json &req_data, nlohmann::json &resp_data,
      std::unordered_map<std::string, std::string> &resp_headers);

  // 3GPP TS 29.573 POST /n32f-forward/v1/n32f-process
  bool handle_n32f_process_post(
      const nlohmann::json &req_data, nlohmann::json &resp_data,
      std::unordered_map<std::string, std::string> &resp_headers);

  // 3GPP TS 29.573 OPTIONS /n32f-forward/v1/n32f-process
  bool handle_n32f_process_options(nlohmann::json &resp_data);

  bool create_n32f_process_request(const std::string &authority,
                                   const std::string &path,
                                   const std::string &method,
                                   const std::string &body,
                                   nlohmann::json &req_body);

private:
  bool validate_n32f_message(const nlohmann::json &req_data) const;

  bool send_http_request_to_target(
      const std::string &authority, const std::string &path,
      const std::string &method_str, const std::string &payload,
      const std::unordered_map<std::string, std::string> &headers,
      nlohmann::json &response_json, long &status_code,
      nf_http_response *raw_response = nullptr);

  // Build the JWE of an N32-f message, protected with `key`
  bool build_reformatted_data(const std::string &method_or_status,
                              const std::string &path,
                              const std::string &authority,
                              const std::string &body,
                              const std::vector<uint8_t> &key,
                              oai::_3gpp::model::FlatJweJson &out_reformatted,
                              const std::unordered_map<std::string, std::string>
                                  &response_headers = {});

  // Verify the JWE of a received N32-f message against the established
  // context and `key`, and return its decoded aad and its payload. Nothing of
  // the message may be used when this fails.
  bool open_reformatted_data(
      const oai::_3gpp::model::FlatJweJson &reformatted_data,
      const std::vector<uint8_t> &key, std::string &decoded_aad,
      std::string &body) const;

  bool parse_aad(const std::string &decoded_aad, std::string &method,
                 std::string &path, std::string &authority,
                 std::unordered_map<std::string, std::string> &headers) const;

  std::string m_n32f_context_id;
  std::string m_peer_sepp_fqdn;
  std::string m_local_nrf_uri{"http://127.0.0.1:8080"};
  std::string m_security_capability{"PRINS"};

  // AES-128-GCM keys of the established context, one per message direction
  std::vector<uint8_t> m_request_key;
  std::vector<uint8_t> m_response_key;

  nf_forward_callback m_nf_forward_cb{nullptr};
};

} // namespace oai::sepp::app

#endif /* FILE_SEPP_N32F_FORWARD_HPP_SEEN */