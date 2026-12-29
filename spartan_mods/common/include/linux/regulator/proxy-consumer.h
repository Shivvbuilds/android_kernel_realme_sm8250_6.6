#ifndef _SPARTAN_PROXY_CONSUMER_H
#define _SPARTAN_PROXY_CONSUMER_H
#include <linux/device.h>
#include <linux/of.h>
static inline int devm_regulator_proxy_consumer_register(struct device *dev, struct device_node *np) { return 0; }
static inline void regulator_proxy_consumer_sync_state(struct device *dev) {}
#endif
