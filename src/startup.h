#pragma once

#include <QString>

namespace startup {

// Registration for this user. The OS can independently suppress login items.
bool enabled();
bool setEnabled(bool enabled, QString *error = nullptr);

} // namespace startup
