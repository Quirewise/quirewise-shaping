#include "quirewise/shaping/shaping.h"
#include <cstdio>
int main() {
    QwsOptions opt = QWS_OPTIONS_INIT;
    if (qws_order_clusters(nullptr, 0, &opt, nullptr, nullptr, nullptr, nullptr) != QWS_OK) return 1;
    std::printf("shaping installed C++ consumer ok: %s\n", qws_version_string());
    return 0;
}
