/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#pragma once

#include <openssl/x509.h>
#include <string>
#include <vector>

namespace oai::sepp::app::peer_auth {

/*
 * FQDNs of the SEPPs of the configured roaming partners
 * (enable_roaming.roaming_partners), sepp.5gc.mnc<MNC>.mcc<MCC>.3gppnetwork.org
 * as in TS 23.003, with the MNC as configured and with 3 digits.
 */
std::vector<std::string> roaming_partner_sepp_fqdns();

/*
 * Whether an FQDN, e.g. the "sender" of an N32-c message, is the SEPP of a
 * configured roaming partner
 */
bool is_roaming_partner_sepp(const std::string &fqdn);

/*
 * Whether a certificate is issued for the SEPP of a configured roaming partner
 * @param [X509 *] cert: certificate presented by the peer
 * @param [std::string &] matched_fqdn: the roaming partner SEPP it matches
 */
bool is_roaming_partner_certificate(X509 *cert, std::string &matched_fqdn);

/*
 * Domain of the PLMN of this SEPP, from its own FQDN (nfs.sepp.host), e.g.
 * 5gc.mnc20.mcc999.3gppnetwork.org; empty when the host is not an FQDN
 */
std::string local_plmn_domain();

/*
 * Whether an N32-f message may be forwarded to this endpoint: only hosts of
 * the PLMN of this SEPP are served
 * @param [const std::string &] endpoint: [scheme://]host[:port][/path]
 */
bool is_local_plmn_endpoint(const std::string &endpoint);

} // namespace oai::sepp::app::peer_auth
