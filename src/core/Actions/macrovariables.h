#ifndef MACROVARIABLES_H
#define MACROVARIABLES_H

#include <QString>

namespace MacroVariables {
QString currentClipboardText();
QString expand(const QString &input);
}

#endif // MACROVARIABLES_H
