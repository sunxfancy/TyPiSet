#pragma once
#include <quickjs.h>

namespace typiset {
int package_exports(JSContext* context, JSModuleDef* module, bool declare);
}
