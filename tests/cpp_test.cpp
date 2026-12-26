#include "quirewise/shaping/shaping.h"
#include <cstdio>
int main() {
    QwsOptions options = QWS_OPTIONS_INIT;
    const QwsStatus s = qws_order_clusters(nullptr, 0, &options, nullptr, nullptr, nullptr, nullptr);
    if (s != QWS_OK || qws_abi_version() != 1u) return 1;
    std::printf("shaping C++ consumer ok: %s\n", qws_version_string());
    return 0;
}
