/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#include "sepp_peer_auth.hpp"

#include <algorithm>
#include <memory>
#include <openssl/x509v3.h>

#include "sepp_config.hpp"

extern std::unique_ptr<oai::config::sepp::sepp_config> sepp_cfg;

namespace oai::sepp::app::peer_auth {

namespace {
//------------------------------------------------------------------------------
std::string to_lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return s;
}

//------------------------------------------------------------------------------
// Host of [scheme://][userinfo@]host[:port][/path], lower case
std::string host_of(const std::string &endpoint) {
  std::string host = endpoint;
  if (auto pos = host.find("://"); pos != std::string::npos)
    host.erase(0, pos + 3);
  if (auto pos = host.find_first_of("/?#"); pos != std::string::npos)
    host.erase(pos);
  if (auto pos = host.rfind('@'); pos != std::string::npos)
    host.erase(0, pos + 1);
  if (!host.empty() && host.front() == '[') {
    // IPv6 literal
    auto end = host.find(']');
    host = (end == std::string::npos) ? "" : host.substr(1, end - 1);
  } else if (auto pos = host.rfind(':'); pos != std::string::npos) {
    host.erase(pos);
  }
  return to_lower(host);
}
} // namespace

//------------------------------------------------------------------------------
std::vector<std::string> roaming_partner_sepp_fqdns() {
  std::vector<std::string> fqdns;
  if (!sepp_cfg)
    return fqdns;
  for (const auto &plmn : sepp_cfg->get_roaming_config().get_roaming_partners()) {
    const std::string &mcc = plmn.mcc.get_value();
    const std::string &mnc = plmn.mnc.get_value();
    if (mcc.empty() || mnc.empty())
      continue;
    fqdns.push_back(
        to_lower("sepp.5gc.mnc" + mnc + ".mcc" + mcc + ".3gppnetwork.org"));
    if (mnc.size() < 3) {
      fqdns.push_back(to_lower("sepp.5gc.mnc" +
                               std::string(3 - mnc.size(), '0') + mnc + ".mcc" +
                               mcc + ".3gppnetwork.org"));
    }
  }
  return fqdns;
}

//------------------------------------------------------------------------------
bool is_roaming_partner_sepp(const std::string &fqdn) {
  const std::string name = to_lower(fqdn);
  const auto partners = roaming_partner_sepp_fqdns();
  return std::find(partners.begin(), partners.end(), name) != partners.end();
}

//------------------------------------------------------------------------------
bool is_roaming_partner_certificate(X509 *cert, std::string &matched_fqdn) {
  if (!cert)
    return false;
  for (const auto &fqdn : roaming_partner_sepp_fqdns()) {
    if (X509_check_host(cert, fqdn.c_str(), fqdn.size(), 0, nullptr) == 1) {
      matched_fqdn = fqdn;
      return true;
    }
  }
  return false;
}

//------------------------------------------------------------------------------
std::string local_plmn_domain() {
  if (!sepp_cfg)
    return {};
  const std::string host = to_lower(sepp_cfg->local().get_sbi().get_host());
  const auto dot = host.find('.');
  if (dot == std::string::npos || dot + 1 >= host.size())
    return {};
  return host.substr(dot + 1);
}

//------------------------------------------------------------------------------
bool is_local_plmn_endpoint(const std::string &endpoint) {
  const std::string domain = local_plmn_domain();
  const std::string host = host_of(endpoint);
  if (domain.empty() || host.empty())
    return false;
  const std::string suffix = "." + domain;
  return host.size() > suffix.size() &&
         host.compare(host.size() - suffix.size(), suffix.size(), suffix) == 0;
}

} // namespace oai::sepp::app::peer_auth
