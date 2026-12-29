#ifndef _SPARTAN_DEBUG_REGULATOR_H
#define _SPARTAN_DEBUG_REGULATOR_H
#include <linux/device.h>
struct regulator_dev;
static inline int devm_regulator_debug_register(struct device *dev, struct regulator_dev *rdev) { return 0; }
#endif
