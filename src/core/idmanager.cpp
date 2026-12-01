#include "idmanager.h"

QString IDmanager::getNextID(const QString& prefix) {
    const QString key = prefix.toUpper();
    if (!idCounters.contains(key)) {
        idCounters[key] = 1;
    }

    QString newID = prefix + "_" + QString::number(idCounters[key]);
    idCounters[key]++;
    return newID;
}

void IDmanager::registerID(const QString& idP) {
    int sepIdx = idP.lastIndexOf('_');
    if (sepIdx > 0 && sepIdx < idP.length() - 1) {
        const QString key = idP.left(sepIdx).toUpper();
        bool ok = false;
        int num = idP.mid(sepIdx + 1).toInt(&ok);
        if (ok && num >= idCounters.value(key, 1)) {
            idCounters[key] = num + 1;
        }
    }
}

void IDmanager::resetPrefix(const QString& prefix) {
    idCounters.remove(prefix.toUpper());
}
