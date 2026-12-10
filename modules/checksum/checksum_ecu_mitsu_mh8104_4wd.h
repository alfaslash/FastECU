#ifndef CHECKSUM_ECU_MITSU_MH8104_4WD_H
#define CHECKSUM_ECU_MITSU_MH8104_4WD_H

#include <QByteArray>
#include <QDebug>
#include <QMessageBox>

class ChecksumEcuMitsuMH81044wd
{
public:
    ChecksumEcuMitsuMH81044wd();
    ~ChecksumEcuMitsuMH81044wd();

    static QByteArray calculate_checksum(QByteArray romData, bool *ok = nullptr);
};

#endif // CHECKSUM_ECU_MITSU_MH8104_4WD_H
