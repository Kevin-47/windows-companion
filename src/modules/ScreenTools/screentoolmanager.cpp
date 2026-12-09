#include "screentoolmanager.h"
#include <QApplication>
#include <QClipboard>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QProcess>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QUuid>
#include <QWidget>

class ScreenCaptureOverlay : public QWidget
{
    Q_OBJECT
public:
    enum Mode {
        ColorPicker,
        OcrRegion
    };

    ScreenCaptureOverlay(Mode mode, const QPixmap &desktopPixmap, const QRect &virtualGeo, QWidget *parent = nullptr)
        : QWidget(parent)
        , m_mode(mode)
        , m_desktopPixmap(desktopPixmap)
        , m_desktopImage(desktopPixmap.toImage())
        , m_virtualGeo(virtualGeo)
    {
        setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
        setAttribute(Qt::WA_DeleteOnClose);
        setMouseTracking(true);
        setCursor(Qt::CrossCursor);
        setGeometry(m_virtualGeo);
    }

signals:
    void colorSelected(const QColor &color);
    void regionSelected(const QImage &cropped);
    void cancelled();

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.drawPixmap(rect(), m_desktopPixmap);
        const qreal dpr = m_desktopPixmap.devicePixelRatio();

        if (m_mode == OcrRegion) {
            p.fillRect(rect(), QColor(0, 0, 0, 95));
            if (m_dragging && !m_selectionRect.isNull()) {
                const QRect norm = m_selectionRect.normalized();
                const QRect srcNorm(
                    qRound(norm.x() * dpr),
                    qRound(norm.y() * dpr),
                    qRound(norm.width() * dpr),
                    qRound(norm.height() * dpr));
                p.drawPixmap(norm, m_desktopPixmap, srcNorm);
                p.setPen(QPen(QColor(96, 205, 255), 2));
                p.drawRect(norm);
            }
            return;
        }

        // ColorPicker magnifier loupe
        const QPoint cursor = mapFromGlobal(QCursor::pos());
        if (!rect().contains(cursor)) {
            return;
        }

        const int sampleRadius = 7; // 15x15 pixels
        const int zoom = 8;
        const int loupeSize = (sampleRadius * 2 + 1) * zoom;
        int lx = cursor.x() + 24;
        int ly = cursor.y() + 24;
        if (lx + loupeSize + 10 > width()) lx = cursor.x() - loupeSize - 24;
        if (ly + loupeSize + 44 > height()) ly = cursor.y() - loupeSize - 44;

        const QRect loupeRect(lx, ly, loupeSize, loupeSize);
        const int px = qRound(cursor.x() * dpr);
        const int py = qRound(cursor.y() * dpr);
        const QRect srcRect(px - sampleRadius, py - sampleRadius,
                            sampleRadius * 2 + 1, sampleRadius * 2 + 1);

        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        p.drawPixmap(loupeRect, m_desktopPixmap, srcRect);

        // Center pixel crosshair
        const QRect centerBox(lx + sampleRadius * zoom, ly + sampleRadius * zoom, zoom, zoom);
        p.setPen(QPen(Qt::white, 1));
        p.drawRect(centerBox);
        p.setPen(QPen(Qt::black, 1));
        p.drawRect(centerBox.adjusted(-1, -1, 1, 1));

        // Loupe border
        p.setPen(QPen(QColor(96, 205, 255), 2));
        p.drawRect(loupeRect);

        // Info badge below loupe
        const QColor c = colorAtWidgetPos(cursor);
        const QString hex = c.name(QColor::HexRgb).toUpper();
        const QString label = QStringLiteral(" %1  RGB(%2,%3,%4)").arg(hex).arg(c.red()).arg(c.green()).arg(c.blue());

        const QRect badgeRect(lx, ly + loupeSize + 4, loupeSize + 36, 26);
        p.fillRect(badgeRect, QColor(24, 24, 24, 230));
        p.setPen(QColor(96, 205, 255));
        p.drawRect(badgeRect);

        p.fillRect(lx + 5, ly + loupeSize + 9, 16, 16, c);
        p.setPen(Qt::white);
        p.drawText(badgeRect.adjusted(24, 0, -4, 0), Qt::AlignVCenter | Qt::AlignLeft, label);
    }

    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (m_mode == OcrRegion && m_dragging) {
            m_selectionRect.setBottomRight(e->pos());
        }
        update();
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::RightButton) {
            emit cancelled();
            close();
            return;
        }
        if (e->button() == Qt::LeftButton) {
            if (m_mode == ColorPicker) {
                emit colorSelected(colorAtWidgetPos(e->pos()));
                close();
            } else {
                m_dragging = true;
                m_selectionRect = QRect(e->pos(), e->pos());
                update();
            }
        }
    }

    void mouseReleaseEvent(QMouseEvent *e) override
    {
        if (m_mode == OcrRegion && e->button() == Qt::LeftButton && m_dragging) {
            m_dragging = false;
            m_selectionRect.setBottomRight(e->pos());
            const QRect norm = m_selectionRect.normalized();
            if (norm.width() >= 8 && norm.height() >= 8) {
                const qreal dpr = m_desktopPixmap.devicePixelRatio();
                const QRect imgRect(
                    qRound(norm.x() * dpr),
                    qRound(norm.y() * dpr),
                    qRound(norm.width() * dpr),
                    qRound(norm.height() * dpr));
                emit regionSelected(m_desktopImage.copy(imgRect));
            } else {
                emit cancelled();
            }
            close();
        }
    }

    void keyPressEvent(QKeyEvent *e) override
    {
        if (e->key() == Qt::Key_Escape) {
            emit cancelled();
            close();
        }
    }

private:
    QColor colorAtWidgetPos(const QPoint &pos) const
    {
        const qreal dpr = m_desktopPixmap.devicePixelRatio();
        const int ix = qBound(0, qRound(pos.x() * dpr), m_desktopImage.width() - 1);
        const int iy = qBound(0, qRound(pos.y() * dpr), m_desktopImage.height() - 1);
        return m_desktopImage.pixelColor(ix, iy);
    }

    Mode m_mode;
    QPixmap m_desktopPixmap;
    QImage m_desktopImage;
    QRect m_virtualGeo;
    bool m_dragging = false;
    QRect m_selectionRect;
};

ScreenToolManager::ScreenToolManager(QObject *parent)
    : QObject(parent)
{
    QSettings settings;
    m_colorShortcut = settings.value(QStringLiteral("colorPickerShortcut"), QStringLiteral("Ctrl+Shift+C")).toString();
    m_ocrShortcut = settings.value(QStringLiteral("quickOcrShortcut"), QStringLiteral("Ctrl+Shift+O")).toString();
    registerHotkeys();
}

ScreenToolManager::~ScreenToolManager()
{
    delete m_colorHotkey;
    delete m_ocrHotkey;
}

void ScreenToolManager::setColorPickerShortcut(const QString &shortcut)
{
    m_colorShortcut = shortcut.trimmed();
    QSettings settings;
    settings.setValue(QStringLiteral("colorPickerShortcut"), m_colorShortcut);
    registerHotkeys();
}

void ScreenToolManager::setOcrShortcut(const QString &shortcut)
{
    m_ocrShortcut = shortcut.trimmed();
    QSettings settings;
    settings.setValue(QStringLiteral("quickOcrShortcut"), m_ocrShortcut);
    registerHotkeys();
}

void ScreenToolManager::registerHotkeys()
{
    delete m_colorHotkey;
    m_colorHotkey = nullptr;
    delete m_ocrHotkey;
    m_ocrHotkey = nullptr;

    if (!m_colorShortcut.isEmpty()) {
        const QKeySequence seq(m_colorShortcut);
        if (!seq.isEmpty()) {
            m_colorHotkey = new QHotkey(seq, true, this);
            connect(m_colorHotkey, &QHotkey::activated, this, &ScreenToolManager::startColorPicker);
        }
    }

    if (!m_ocrShortcut.isEmpty()) {
        const QKeySequence seq(m_ocrShortcut);
        if (!seq.isEmpty()) {
            m_ocrHotkey = new QHotkey(seq, true, this);
            connect(m_ocrHotkey, &QHotkey::activated, this, &ScreenToolManager::startQuickOcr);
        }
    }
}

namespace {
bool captureVirtualDesktop(QPixmap &outPixmap, QRect &outVirtualGeo)
{
    QScreen *primary = QGuiApplication::primaryScreen();
    if (!primary) return false;
    outVirtualGeo = primary->virtualGeometry();
    outPixmap = primary->grabWindow(0, outVirtualGeo.x(), outVirtualGeo.y(), outVirtualGeo.width(), outVirtualGeo.height());
    return !outPixmap.isNull();
}
}

void ScreenToolManager::startColorPicker()
{
    if (m_activeOverlay) {
        return;
    }

    QPixmap desktop;
    QRect geo;
    if (!captureVirtualDesktop(desktop, geo)) {
        return;
    }

    m_activeOverlay = new ScreenCaptureOverlay(ScreenCaptureOverlay::ColorPicker, desktop, geo);
    connect(m_activeOverlay, &QObject::destroyed, this, [this]() { m_activeOverlay = nullptr; });
    connect(m_activeOverlay, &ScreenCaptureOverlay::colorSelected, this, [this](const QColor &color) {
        const QString hex = color.name(QColor::HexRgb).toUpper();
        if (QClipboard *cb = QGuiApplication::clipboard()) {
            cb->setText(hex);
        }
        emit colorPicked(color, hex);
        emit statusMessage(QStringLiteral("Color Picked"), QStringLiteral("Copied %1 to clipboard").arg(hex));
    });
    m_activeOverlay->show();
    m_activeOverlay->raise();
    m_activeOverlay->activateWindow();
}

void ScreenToolManager::startQuickOcr()
{
    if (m_activeOverlay) {
        return;
    }

    QPixmap desktop;
    QRect geo;
    if (!captureVirtualDesktop(desktop, geo)) {
        return;
    }

    m_activeOverlay = new ScreenCaptureOverlay(ScreenCaptureOverlay::OcrRegion, desktop, geo);
    connect(m_activeOverlay, &QObject::destroyed, this, [this]() { m_activeOverlay = nullptr; });
    connect(m_activeOverlay, &ScreenCaptureOverlay::regionSelected, this, [this](const QImage &cropped) {
        runWindowsOcr(cropped);
    });
    m_activeOverlay->show();
    m_activeOverlay->raise();
    m_activeOverlay->activateWindow();
}

void ScreenToolManager::runWindowsOcr(const QImage &image)
{
    if (image.isNull()) {
        emit ocrFailed(QStringLiteral("Captured region is empty."));
        return;
    }

    const QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    const QString id = QUuid::createUuid().toString(QUuid::Id128);
    const QString imgPath = QDir(tempDir).filePath(QStringLiteral("wc_ocr_%1.png").arg(id));
    const QString psPath = QDir(tempDir).filePath(QStringLiteral("wc_ocr_%1.ps1").arg(id));

    if (!image.save(imgPath, "PNG")) {
        emit ocrFailed(QStringLiteral("Failed to save temporary OCR image."));
        return;
    }

    const QString psScript = QStringLiteral(
        "param([string]$ImagePath)\n"
        "$ErrorActionPreference = 'Stop'\n"
        "Add-Type -AssemblyName System.Runtime.WindowsRuntime\n"
        "$asTaskGeneric = ([System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object { $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1' })[0]\n"
        "function Await($WinRtTask, $ResultType) {\n"
        "    $asTask = $asTaskGeneric.MakeGenericMethod($ResultType)\n"
        "    $netTask = $asTask.Invoke($null, @($WinRtTask))\n"
        "    $netTask.Wait(-1) | Out-Null\n"
        "    return $netTask.Result\n"
        "}\n"
        "[Windows.Storage.StorageFile,Windows.Storage,ContentType=WindowsRuntime] | Out-Null\n"
        "[Windows.Graphics.Imaging.BitmapDecoder,Windows.Graphics.Imaging,ContentType=WindowsRuntime] | Out-Null\n"
        "[Windows.Media.Ocr.OcrEngine,Windows.Media.Ocr,ContentType=WindowsRuntime] | Out-Null\n"
        "$file = Await ([Windows.Storage.StorageFile]::GetFileFromPathAsync($ImagePath)) ([Windows.Storage.StorageFile])\n"
        "$stream = Await ($file.OpenAsync([Windows.Storage.FileAccessMode]::Read)) ([Windows.Storage.Streams.IRandomAccessStream])\n"
        "$decoder = Await ([Windows.Graphics.Imaging.BitmapDecoder]::CreateAsync($stream)) ([Windows.Graphics.Imaging.BitmapDecoder])\n"
        "$bitmap = Await ($decoder.GetSoftwareBitmapAsync()) ([Windows.Graphics.Imaging.SoftwareBitmap])\n"
        "$engine = [Windows.Media.Ocr.OcrEngine]::TryCreateFromUserProfileLanguages()\n"
        "if ($null -eq $engine) { throw 'Windows OCR engine unavailable for current language profile.' }\n"
        "$result = Await ($engine.RecognizeAsync($bitmap)) ([Windows.Media.Ocr.OcrResult])\n"
        "$stream.Dispose()\n"
        "[Console]::OutputEncoding = [System.Text.Encoding]::UTF8\n"
        "Write-Output $result.Text\n"
    );

    QFile scriptFile(psPath);
    if (!scriptFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QFile::remove(imgPath);
        emit ocrFailed(QStringLiteral("Failed to write temporary OCR script."));
        return;
    }
    scriptFile.write(psScript.toUtf8());
    scriptFile.close();

    QProcess *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc, imgPath, psPath](int exitCode, QProcess::ExitStatus) {
        const QString stdoutText = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
        const QString stderrText = QString::fromUtf8(proc->readAllStandardError()).trimmed();

        QFile::remove(imgPath);
        QFile::remove(psPath);
        proc->deleteLater();

        if (exitCode != 0) {
            emit ocrFailed(stderrText.isEmpty() ? QStringLiteral("OCR failed.") : stderrText);
            emit statusMessage(QStringLiteral("Quick OCR Failed"), stderrText);
            return;
        }

        if (stdoutText.isEmpty()) {
            emit ocrCompleted(QString());
            emit statusMessage(QStringLiteral("Quick OCR"), QStringLiteral("No text detected in selected region."));
            return;
        }

        if (QClipboard *cb = QGuiApplication::clipboard()) {
            cb->setText(stdoutText);
        }
        emit ocrCompleted(stdoutText);
        emit statusMessage(QStringLiteral("Quick OCR"), QStringLiteral("Copied recognized text to clipboard."));
    });

    connect(proc, &QProcess::errorOccurred, this, [this, proc, imgPath, psPath](QProcess::ProcessError) {
        const QString err = proc->errorString();
        QFile::remove(imgPath);
        QFile::remove(psPath);
        proc->deleteLater();
        emit ocrFailed(err);
    });

    proc->start(QStringLiteral("powershell.exe"),
                {QStringLiteral("-NoProfile"), QStringLiteral("-ExecutionPolicy"), QStringLiteral("Bypass"),
                 QStringLiteral("-File"), psPath, QStringLiteral("-ImagePath"), QDir::toNativeSeparators(imgPath)});
}

#include "screentoolmanager.moc"
