#include "checksum_ecu_mitsu_mh8104_4wd.h"
#include "checksum_ecu_mitsu_mh8104_4wd_core.h"

ChecksumEcuMitsuMH81044wd::ChecksumEcuMitsuMH81044wd()
{
}

ChecksumEcuMitsuMH81044wd::~ChecksumEcuMitsuMH81044wd()
{
}

QByteArray ChecksumEcuMitsuMH81044wd::calculate_checksum(QByteArray romData, bool *ok)
{
    using namespace ChecksumEcuMitsuMH81044wdCore;

    if (ok)
        *ok = false;

    uint32_t sum_before = 0;
    const Result result = correct(
        reinterpret_cast<uint8_t *>(romData.data()),
        static_cast<std::size_t>(romData.size()),
        &sum_before);

    switch (result)
    {
    case Result::Unchanged:
        qDebug() << "Mitsubishi 4WD MH8104 CAN checksum OK:"
                 << QString("0x%1").arg(sum_before, 8, 16, QLatin1Char('0'));
        if (ok)
            *ok = true;
        return romData;

    case Result::Corrected:
        qDebug() << "Mitsubishi 4WD MH8104 CAN checksum corrected (was"
                 << QString("0x%1").arg(sum_before, 8, 16, QLatin1Char('0')) << ")";
        QMessageBox::information(nullptr,
            QObject::tr("Mitsubishi 4WD MH8104 Checksum"),
            QObject::tr("Checksums corrected"));
        if (ok)
            *ok = true;
        return romData;

    case Result::InvalidLayout:
        qDebug() << "Mitsubishi 4WD MH8104 CAN checksum: invalid ROM size or markers";
        QMessageBox::warning(nullptr,
            QObject::tr("Mitsubishi 4WD MH8104 Checksum"),
            QObject::tr("Invalid ROM size or markers (expected 512 KB with 0x5AA5/0xA55A markers)."));
        return romData;

    case Result::VerificationFailed:
        qDebug() << "Mitsubishi 4WD MH8104 CAN checksum: verification failed after correction";
        QMessageBox::warning(nullptr,
            QObject::tr("Mitsubishi 4WD MH8104 Checksum"),
            QObject::tr("Checksum verification failed after correction."));
        return romData;
    }

    return romData;
}
