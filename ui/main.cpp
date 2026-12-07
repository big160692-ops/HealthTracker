#include <QApplication>
#include <QBrush>
#include <QColor>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLinearGradient>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QFile>
#include <QFileDialog>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QDate>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QBoxLayout>
#include <QGridLayout>
#include <QHash>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QScreen>
#include <QPainter>
#include <QPainterPath>
#include <QPdfWriter>
#include <QPageSize>
#include <QProcess>
#include <QProcessEnvironment>
#include <QProgressBar>
#include <QPushButton>
#include <QQueue>
#include <QSpinBox>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QResizeEvent>
#include <QTimer>
#include <QTextEdit>
#include <QTextDocument>
#include <QTextCharFormat>
#include <QTime>
#include <QVariantAnimation>
#include <QEasingCurve>
#include <QUrl>
#include <QUrlQuery>
#include <QVector>
#include <QVBoxLayout>
#include <functional>
#include <QTcpServer>
#include <QUuid>
#include <QWidget>

namespace {

const QString ink = QStringLiteral("#172b41");
bool darkPalette = false;

QString themedTextColor(const QString &color)
{
    if (!darkPalette)
        return color;
    if (color == ink || color == QStringLiteral("#071f3e")
        || color == QStringLiteral("#17233c"))
        return QStringLiteral("#eaf2f8");
    if (color == QStringLiteral("#53637a") || color == QStringLiteral("#68788e")
        || color == QStringLiteral("#66758a") || color == QStringLiteral("#78839a")
        || color == QStringLiteral("#7b8490") || color == QStringLiteral("#596a80")
        || color == QStringLiteral("#243c5c"))
        return QStringLiteral("#a7b8c8");
    return color;
}

QFrame *card(const QString &title, const QString &color = QStringLiteral("#ffffff"))
{
    Q_UNUSED(color);
    auto *frame = new QFrame;
    frame->setObjectName(QStringLiteral("card"));
    const QString surface = darkPalette ? QStringLiteral("#1d2b3a") : QStringLiteral("#ffffff");
    const QString border = darkPalette ? QStringLiteral("#2c4054") : QStringLiteral("#e7edf2");
    frame->setStyleSheet(QStringLiteral(
        "QFrame#card{background:%1;border:1px solid %2;border-radius:18px;}")
                             .arg(surface, border));
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(16, 14, 16, 16);
    layout->setSpacing(10);
    if (!title.isEmpty()) {
        auto *heading = new QLabel(title);
        heading->setObjectName(QStringLiteral("cardHeading"));
        heading->setWordWrap(true);
        heading->setStyleSheet(QStringLiteral("font-size:15px;font-weight:700;color:%1;")
                                   .arg(themedTextColor(ink)));
        layout->addWidget(heading);
    }
    return frame;
}

QVBoxLayout *layoutOf(QFrame *frame)
{
    return qobject_cast<QVBoxLayout *>(frame->layout());
}

QLabel *label(const QString &text, int size, bool bold = false, const QString &color = ink)
{
    auto *result = new QLabel(text);
    result->setWordWrap(true);
    result->setProperty("htFontSize", size);
    result->setProperty("htBold", bold);
    result->setProperty("htBaseColor", color);
    result->setStyleSheet(QStringLiteral("font-size:%1px;font-weight:%2;color:%3;background:transparent;")
                              .arg(size)
                              .arg(bold ? 700 : 400)
                              .arg(themedTextColor(color)));
    return result;
}

QFrame *section(const QString &title, const QString &background)
{
    Q_UNUSED(background);
    auto *frame = new QFrame;
    const QString surface = darkPalette ? QStringLiteral("#182635") : QStringLiteral("#ffffff");
    const QString border = darkPalette ? QStringLiteral("#2a3c4f") : QStringLiteral("#e6edf2");
    frame->setStyleSheet(QStringLiteral(
        "QFrame#section{background:%1;border:1px solid %2;border-radius:20px;}")
                             .arg(surface, border));
    frame->setObjectName(QStringLiteral("section"));
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(18, 16, 18, 18);
    layout->setSpacing(14);
    layout->addWidget(label(title, 19, true, ink));
    return frame;
}

class Avatar final : public QWidget {
public:
    explicit Avatar(QWidget *parent = nullptr) : QWidget(parent) { setFixedSize(48, 48); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.translate((width() - 72) / 2.0, (height() - 72) / 2.0);
        p.scale(width() / 72.0, height() / 72.0);
        p.setBrush(QColor("#dceff6"));
        p.setPen(Qt::NoPen);
        p.drawEllipse(QRectF(0, 0, 72, 72));
        p.setBrush(QColor("#78c8e8"));
        p.drawEllipse(QRectF(25, 16, 23, 23));
        p.setBrush(QColor("#2578c6"));
        QPainterPath shoulders;
        shoulders.moveTo(14, 63);
        shoulders.cubicTo(16, 44, 30, 39, 36, 39);
        shoulders.cubicTo(45, 39, 57, 48, 59, 63);
        shoulders.cubicTo(46, 75, 27, 75, 14, 63);
        p.drawPath(shoulders);
    }
};

class CalorieGauge final : public QWidget {
public:
    explicit CalorieGauge(QWidget *parent = nullptr) : QWidget(parent) { setMinimumSize(125, 108); }
    void setProgress(int percent)
    {
        const int bounded = qBound(0, percent, 100);
        if (m_percent == bounded)
            return;
        m_percent = bounded;
        update();
    }
    int progress() const { return m_percent; }
    void animateToProgress(int percent)
    {
        const int target = qBound(0, percent, 100);
        if (m_percent == target)
            return;
        for (QVariantAnimation *previous : findChildren<QVariantAnimation *>())
            previous->stop();
        auto *animation = new QVariantAnimation(this);
        animation->setDuration(450);
        animation->setStartValue(m_percent);
        animation->setEndValue(target);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        connect(animation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
            setProgress(value.toInt());
        });
        animation->start(QAbstractAnimation::DeleteWhenStopped);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal side = qMin(width() - 24, height() - 12);
        const QRectF arc((width() - side) / 2.0, 5, side, side);
        p.setPen(QPen(darkPalette ? QColor("#34485b") : QColor("#e3ebf1"),
                      13, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 0, 180 * 16);
        p.setPen(QPen(QColor("#287bd1"), 13, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 180 * 16, -m_percent * 180 * 16 / 100);
        p.setPen(QColor(darkPalette ? "#eef5fa" : "#172b41"));
        QFont font = p.font();
        font.setPointSize(21);
        p.setFont(font);
        p.drawText(QRectF(0, height() * .28, width(), height() * .50),
                   Qt::AlignCenter, QStringLiteral("%1%").arg(m_percent));
    }

private:
    int m_percent = 0;
};

class WaterDrop final : public QWidget {
public:
    explicit WaterDrop(QWidget *parent = nullptr) : QWidget(parent) { setMinimumSize(98, 116); }
    void setProgress(int percent)
    {
        const int bounded = qBound(0, percent, 100);
        if (m_percent == bounded)
            return;
        m_percent = bounded;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal h = qMin(qreal(height() - 12), 108.0);
        QPainterPath drop;
        drop.moveTo(width() / 2.0, 5);
        drop.cubicTo(width() / 2.0 - 12, h * .32, 7, h * .53, 7, h * .68);
        drop.cubicTo(7, h * .92, width() / 2.0 - 20, h, width() / 2.0, h);
        drop.cubicTo(width() / 2.0 + 20, h, width() - 7, h * .92, width() - 7, h * .68);
        drop.cubicTo(width() - 7, h * .53, width() / 2.0 + 12, h * .32, width() / 2.0, 5);
        QLinearGradient fill(0, 5, width(), h);
        fill.setColorAt(0, QColor("#7beaff"));
        fill.setColorAt(.55, QColor("#38b3ff"));
        fill.setColorAt(1, QColor("#126be5"));
        p.setPen(Qt::NoPen);
        p.setBrush(fill);
        p.drawPath(drop);
        p.setPen(Qt::white);
        QFont font = p.font();
        font.setPointSize(17);
        font.setBold(true);
        p.setFont(font);
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("%1%").arg(m_percent));
    }

private:
    int m_percent = 80;
};

class TrendChart final : public QWidget {
public:
    explicit TrendChart(QWidget *parent = nullptr) : QWidget(parent) { setMinimumHeight(235); }
    void setSeries(const QJsonArray &labels, const QJsonArray &awake, const QJsonArray &sleep)
    {
        m_labels = labels;
        m_awake = awake;
        m_sleep = sleep;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QFont axisFont = p.font();
        axisFont.setPixelSize(12);
        p.setFont(axisFont);
        const QRectF plot(31, 17, width() - 43, height() - 45);
        for (int i = 0; i <= 4; ++i) {
            const qreal y = plot.top() + i * plot.height() / 4;
            p.setPen(darkPalette ? QColor("#35495c") : QColor("#dce8f0"));
            p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
                p.setPen(darkPalette ? QColor("#a7b8c8") : QColor("#607386"));
            p.drawText(QRectF(0, y - 9, 27, 18), Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(12 - i * 3));
        }
        drawLine(p, plot, m_awake, QColor("#62bfd5"));
        drawLine(p, plot, m_sleep, QColor("#287bd1"));
        p.setPen(darkPalette ? QColor("#a7b8c8") : QColor("#607386"));
        for (int i = 0; i < m_labels.size(); ++i) {
            const qreal x = plot.left() + i * plot.width() / qMax(1, m_labels.size() - 1);
            const qreal labelLeft = qBound(0.0, x - 24.0, qreal(width() - 48));
            p.drawText(QRectF(labelLeft, plot.bottom() + 8, 48, 20), Qt::AlignCenter,
                       m_labels.at(i).toString());
        }
    }

private:
    void drawLine(QPainter &p, const QRectF &plot, const QJsonArray &values, const QColor &color)
    {
        if (values.size() < 2)
            return;
        auto pointAt = [&plot, &values](int index) {
            const qreal x = plot.left() + index * plot.width() / (values.size() - 1);
            const qreal y = plot.bottom() - values.at(index).toDouble() / 12.0 * plot.height();
            return QPointF(x, y);
        };
        QPainterPath path;
        path.moveTo(pointAt(0));
        for (int i = 0; i + 1 < values.size(); ++i) {
            const QPointF previous = pointAt(qMax(0, i - 1));
            const QPointF start = pointAt(i);
            const QPointF end = pointAt(i + 1);
            const QPointF next = pointAt(qMin(values.size() - 1, i + 2));
            const QPointF control1 = start + (end - previous) / 6.0;
            const QPointF control2 = end - (next - start) / 6.0;
            path.cubicTo(control1, control2, end);
        }
        p.setPen(QPen(color, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        for (int i = 0; i < values.size(); ++i) {
            p.drawEllipse(pointAt(i), 4, 4);
        }
    }

    QJsonArray m_labels, m_awake, m_sleep;
};

class StepsChart final : public QWidget {
public:
    explicit StepsChart(QWidget *parent = nullptr) : QWidget(parent) { setMinimumHeight(130); }
    void setValues(const QJsonArray &values, int goal = 10000)
    {
        const int boundedGoal = qMax(1, goal);
        if (m_values == values && m_goal == boundedGoal)
            return;
        m_values = values;
        m_goal = boundedGoal;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QFont axisFont = p.font();
        axisFont.setPixelSize(12);
        p.setFont(axisFont);
        const qreal chartWidth = width() - 20;
        const qreal base = height() - 25;
        const qreal slot = chartWidth / qMax(1, m_values.size());
        for (int i = 0; i < m_values.size(); ++i) {
            const QJsonObject item = m_values.at(i).toObject();
            const qreal barHeight = qBound(8.0, item.value("count").toDouble() / m_goal * (height() - 48), height() - 48.0);
            const QRectF bar(10 + i * slot + slot * .16, base - barHeight, slot * .68, barHeight);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#287bd1"));
            p.drawRoundedRect(bar, 5, 5);
            p.setPen(darkPalette ? QColor("#a7b8c8") : QColor("#607386"));
            p.drawText(QRectF(10 + i * slot, base + 4, slot, 18), Qt::AlignCenter,
                       item.value("day").toString().left(3));
        }
    }

private:
    QJsonArray m_values;
    int m_goal = 10000;
};

class ProgressRing final : public QWidget {
public:
    explicit ProgressRing(const QColor &color, QWidget *parent = nullptr)
        : QWidget(parent), m_color(color) { setMinimumSize(200, 200); }
    void setProgress(int percent)
    {
        const int bounded = qBound(0, percent, 100);
        if (m_percent == bounded)
            return;
        m_percent = bounded;
        update();
    }
    int progress() const { return m_percent; }
    void animateToProgress(int percent)
    {
        const int target = qBound(0, percent, 100);
        if (m_percent == target)
            return;
        for (QVariantAnimation *previous : findChildren<QVariantAnimation *>())
            previous->stop();
        auto *animation = new QVariantAnimation(this);
        animation->setDuration(650);
        animation->setStartValue(m_percent);
        animation->setEndValue(target);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        connect(animation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
            setProgress(value.toInt());
        });
        animation->start(QAbstractAnimation::DeleteWhenStopped);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal side = qMin(width(), height()) - 30;
        const QRectF arc((width() - side) / 2, (height() - side) / 2, side, side);
        p.setPen(QPen(darkPalette ? QColor("#34485b") : QColor("#e3ebf1"),
                      25, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 90 * 16, -360 * 16);
        p.setPen(QPen(m_color, 25, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 90 * 16, -m_percent * 360 * 16 / 100);
        p.setPen(darkPalette ? QColor("#eef5fa") : QColor("#172b41"));
        QFont font = p.font();
        font.setPointSize(39);
        font.setBold(true);
        p.setFont(font);
        p.drawText(rect(), Qt::AlignCenter, QString::number(m_percent) + "%");
    }

private:
    QColor m_color;
    int m_percent = 0;
};

class HeartTrace final : public QWidget {
public:
    explicit HeartTrace(QWidget *parent = nullptr) : QWidget(parent) { setMinimumHeight(70); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal mid = height() / 2.0;
        const qreal scale = width();
        const QVector<qreal> points{0, 0, .24, 0, .29, -.04, .33, .18, .39, -.75, .47, .68,
                                    .52, -.18, .57, .12, .62, -.1, .68, 0, 1, 0};
        QPainterPath path;
        for (int i = 0; i + 1 < points.size(); i += 2) {
            const QPointF point(points.at(i) * scale, mid + points.at(i + 1) * height() * .43);
            if (i == 0) path.moveTo(point); else path.lineTo(point);
        }
        p.setPen(QPen(QColor("#287bd1"), 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);
    }
};

class WeightTrendChart final : public QWidget {
public:
    explicit WeightTrendChart(QWidget *parent = nullptr) : QWidget(parent) { setMinimumHeight(190); }
    void setValues(const QJsonArray &values)
    {
        if (m_values == values)
            return;
        m_values = values;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QFont axisFont = p.font();
        axisFont.setPixelSize(12);
        p.setFont(axisFont);
        const QRectF plot(38, 15, width() - 52, height() - 42);
        if (m_values.isEmpty()) {
            p.setPen(darkPalette ? QColor("#a7b8c8") : QColor("#68788e"));
            p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Log weight to see your trend"));
            return;
        }
        qreal low = 10000, high = 0;
        for (const auto &value : m_values) {
            const qreal weight = value.toObject().value("weight_kg").toDouble();
            low = qMin(low, weight);
            high = qMax(high, weight);
        }
        const qreal range = qMax(qreal(2), high - low);
        for (int i = 0; i <= 2; ++i) {
            const qreal y = plot.top() + i * plot.height() / 2;
            p.setPen(darkPalette ? QColor("#35495c") : QColor("#e3ebf1"));
            p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        }
        QPainterPath line;
        for (int i = 0; i < m_values.size(); ++i) {
            const qreal x = plot.left() + (m_values.size() == 1 ? .5 : qreal(i) / (m_values.size() - 1)) * plot.width();
            const qreal weight = m_values.at(i).toObject().value("weight_kg").toDouble();
            const qreal y = plot.bottom() - (weight - low + range * .12) / (range * 1.24) * plot.height();
            if (i == 0) line.moveTo(x, y); else line.lineTo(x, y);
            p.setPen(darkPalette ? QColor("#a7b8c8") : QColor("#607386"));
            const QString date = m_values.at(i).toObject().value("date").toString().right(5);
            p.drawText(QRectF(x - 25, plot.bottom() + 6, 50, 20), Qt::AlignCenter, date);
        }
        p.setPen(QPen(QColor("#287bd1"), 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(line);
        for (int i = 0; i < m_values.size(); ++i) {
            const qreal x = plot.left() + (m_values.size() == 1 ? .5 : qreal(i) / (m_values.size() - 1)) * plot.width();
            const qreal weight = m_values.at(i).toObject().value("weight_kg").toDouble();
            const qreal y = plot.bottom() - (weight - low + range * .12) / (range * 1.24) * plot.height();
            p.setBrush(QColor("#287bd1"));
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(x, y), 4, 4);
        }
    }

private:
    QJsonArray m_values;
};

class ExerciseChart final : public QWidget {
public:
    explicit ExerciseChart(QWidget *parent = nullptr) : QWidget(parent) { setMinimumHeight(190); }
    void setValues(const QJsonArray &values)
    {
        if (m_values == values)
            return;
        m_values = values;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QFont axisFont = p.font();
        axisFont.setPixelSize(12);
        p.setFont(axisFont);
        const qreal base = height() - 27;
        const qreal chartHeight = height() - 52;
        const qreal slot = (width() - 24) / qMax(1, m_values.size());
        for (int i = 0; i < m_values.size(); ++i) {
            const QJsonObject item = m_values.at(i).toObject();
            const int minutes = item.value("minutes").toInt();
            const qreal barHeight = qBound(4.0, minutes / 60.0 * chartHeight, chartHeight);
            const QRectF bar(12 + i * slot + slot * .18, base - barHeight, slot * .64, barHeight);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#41b7c9"));
            p.drawRoundedRect(bar, 5, 5);
            p.setPen(darkPalette ? QColor("#a7b8c8") : QColor("#607386"));
            p.drawText(QRectF(12 + i * slot, base + 4, slot, 20), Qt::AlignCenter,
                       item.value("day").toString());
        }
    }
private:
    QJsonArray m_values;
};

class CaloriePie final : public QWidget {
public:
    explicit CaloriePie(QWidget *parent = nullptr) : QWidget(parent) { setMinimumSize(170, 170); }
    void setValues(const QJsonArray &values)
    {
        if (m_values == values)
            return;
        m_values = values;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        int total = 0;
        for (const auto &value : m_values)
            total += qMax(0, value.toObject().value("calories").toInt());
        if (total <= 0) {
            p.setPen(darkPalette ? QColor("#a7b8c8") : QColor("#68788e"));
            p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Log meals to see distribution"));
            return;
        }
        const qreal side = qMin(width(), height()) - 18;
        const QRectF pie((width() - side) / 2, (height() - side) / 2, side, side);
        const QColor colors[] = {QColor("#536ff0"), QColor("#26a69a"), QColor("#ef8b52"),
                                 QColor("#a26fe0"), QColor("#e76a83")};
        int start = 90 * 16;
        for (int i = 0; i < m_values.size(); ++i) {
            const int calories = qMax(0, m_values.at(i).toObject().value("calories").toInt());
            const int span = calories * 360 * 16 / total;
            p.setPen(Qt::NoPen);
            p.setBrush(colors[i % 5]);
            p.drawPie(pie, start, -span);
            start -= span;
        }
    }
private:
    QJsonArray m_values;
};

class HealthAvatar final : public QWidget {
public:
    explicit HealthAvatar(QWidget *parent = nullptr) : QWidget(parent) { setFixedSize(104, 104); }
    void setLevel(int level)
    {
        const int bounded = qBound(0, level, 5);
        if (m_level == bounded)
            return;
        m_level = bounded;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QColor colors[] = {QColor("#dce4ef"), QColor("#c9e8e4"), QColor("#9edcc3"),
                                 QColor("#69c99b"), QColor("#36ad77"), QColor("#e6bc56")};
        const QColor healthy = colors[m_level];
        p.setPen(Qt::NoPen);
        p.setBrush(healthy.lighter(155));
        p.drawEllipse(QRectF(5, 5, 94, 94));
        p.setBrush(healthy);
        p.drawEllipse(QRectF(30, 22, 44, 44));
        p.setBrush(QColor("#263449"));
        p.drawEllipse(QRectF(42, 39, 4, 5));
        p.drawEllipse(QRectF(58, 39, 4, 5));
        p.setPen(QPen(QColor("#263449"), 2, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(QRectF(43, 41, 18, 14), 205 * 16, -130 * 16);
        p.setPen(Qt::NoPen);
        p.setBrush(healthy.darker(110));
        p.drawRoundedRect(QRectF(22, 66, 60, 29), 16, 16);
        if (m_level >= 4) {
            p.setPen(QPen(QColor("#ffffff"), 3, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(45, 80), QPointF(51, 86));
            p.drawLine(QPointF(51, 86), QPointF(63, 73));
        }
    }

private:
    int m_level = 0;
};

class DashboardWindow final : public QWidget {
public:
    DashboardWindow()
    {
        setWindowTitle(QStringLiteral("HealthTracker"));
        const QScreen *screen = QApplication::primaryScreen();
        const int screenWidth = screen ? screen->availableGeometry().width() : 820;
        const int initialWidth = qMax(360, qMin(1280, screenWidth - 48));
        const int windowHeight = screen
                                     ? qMax(480, qMin(1240, screen->availableGeometry().height() - 32))
                                     : 1080;
        resize(initialWidth, windowHeight);
        setMinimumSize(360, 480);
        setMaximumWidth(1360);
        m_compact = initialWidth < 560;
        m_gridColumnCount = columnsForWidth(initialWidth);
        setObjectName(QStringLiteral("dashboardRoot"));
        setStyleSheet(QStringLiteral(
            "QWidget{font-family:'Segoe UI';color:#172b41;}"
            "QWidget#dashboardRoot{background:#f2f6f8;}"
            "QScrollArea,QScrollArea QWidget#qt_scrollarea_viewport{background:#f2f6f8;border:0;}"
            "QScrollBar:vertical{width:8px;background:#e8eef2;margin:4px 0;border-radius:4px;}"
            "QScrollBar::handle:vertical{background:#b8c8d4;border-radius:4px;min-height:40px;}"
            "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;border:0;background:transparent;}"
            "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:#e8eef2;border:0;}"));
        m_network = new QNetworkAccessManager(this);
        m_backend = new QProcess(this);
        auto *root = new QVBoxLayout(this);
        m_rootLayout = root;
        root->setSizeConstraint(QLayout::SetNoConstraint);
        root->setContentsMargins(m_compact ? 12 : 24, m_compact ? 12 : 20,
                                 m_compact ? 12 : 24, m_compact ? 12 : 18);
        root->setSpacing(14);

        auto *header = new QHBoxLayout;
        auto *avatar = new Avatar;
        auto *welcome = new QVBoxLayout;
        m_greeting = label(QStringLiteral("Good Morning"), 23, true, ink);
        m_name = label(QStringLiteral("USER"), 13, true, "#66758a");
        welcome->addWidget(m_greeting);
        welcome->addWidget(m_name);
        welcome->setSpacing(0);
        header->addWidget(avatar);
        header->addLayout(welcome);
        header->addStretch();
        root->addLayout(header);

        auto *navigation = new QHBoxLayout;
        navigation->setSpacing(5);
        const QString pages[] = {
            QStringLiteral("Today"), QStringLiteral("Track"),
            QStringLiteral("Trends"), QStringLiteral("Calendar"),
            QStringLiteral("Profile")};
        for (const QString &page : pages) {
            auto *button = new QPushButton(page);
            button->setCursor(Qt::PointingHandCursor);
            button->setMinimumHeight(42);
            button->setMinimumWidth(0);
            connect(button, &QPushButton::clicked, this, [this, page] {
                m_activePage = page;
                updateNavigationAppearance();
                renderDashboard(true);
            });
            m_navButtons.append(button);
            navigation->addWidget(button, 1);
        }
        updateNavigationAppearance();
        root->addLayout(navigation);

        m_status = label(QStringLiteral("Starting your local dashboard…"), 12, false, "#78839a");
        m_status->setAlignment(Qt::AlignRight);
        root->addWidget(m_status);
        m_scroll = new QScrollArea;
        m_scroll->setWidgetResizable(true);
        m_scroll->setFrameShape(QFrame::NoFrame);
        m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_scroll->setFocusPolicy(Qt::NoFocus);
        m_scroll->verticalScrollBar()->setSingleStep(18);
        QScroller::grabGesture(m_scroll->viewport(), QScroller::TouchGesture);
        m_content = new QWidget;
        m_content->setObjectName(QStringLiteral("dashboardContent"));
        m_sections = new QGridLayout(m_content);
        m_sections->setSizeConstraint(QLayout::SetNoConstraint);
        m_sections->setContentsMargins(0, 0, 0, 0);
        m_sections->setHorizontalSpacing(14);
        m_sections->setVerticalSpacing(14);
        for (int column = 0; column < m_gridColumnCount; ++column)
            m_sections->setColumnStretch(column, 1);
        m_scroll->setWidget(m_content);
        connect(m_scroll->verticalScrollBar(), &QScrollBar::rangeChanged, this,
            [this](int, int) { applyPendingScrollRestore(); });
        root->addWidget(m_scroll);
        if (screen)
            move(screen->availableGeometry().center() - rect().center());

        connect(m_network, &QNetworkAccessManager::finished, this, [this](QNetworkReply *reply) {
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QByteArray body = reply->readAll();
            const QUrl requestUrl = reply->request().url();
            const QString path = requestUrl.path();
            const QUrlQuery requestQuery(requestUrl);
            reply->deleteLater();
            if (path == QStringLiteral("/api/shutdown"))
                return;
            const bool queuedPost = m_postInFlight && path == m_activePostPath;
            if (status >= 200 && status < 300) {
                m_retryCount = 0;
                if (path == QStringLiteral("/api/health")) {
                    get(QStringLiteral("/api/dashboard"));
                } else if (path == QStringLiteral("/api/report")) {
                    const QJsonObject report = QJsonDocument::fromJson(body).object();
                    const QJsonObject streak = report.value("streak").toObject();
                    const QString reportText = QStringLiteral(
                        "%1 report  ·  %2 to %3\n\n"
                        "Exercise: %4 sessions, %5 minutes, %6 kcal\n"
                        "Average sleep: %7 hours\n"
                        "Weight change: %8 kg\nMeals logged: %9\n"
                        "Steps recorded: %10\nWater today: %11 mL\nHealth score: %12 / 100\n"
                        "Current streak: %13 days  ·  Best: %14 days\n"
                        "Compared with %15 to %16:\n"
                        "Exercise minutes: %17\nWeight trend difference: %18 kg")
                        .arg(report.value("period").toString())
                        .arg(report.value("start").toString(), report.value("end").toString())
                        .arg(report.value("exercise_sessions").toInt())
                        .arg(report.value("exercise_minutes").toInt())
                        .arg(report.value("exercise_calories").toInt())
                        .arg(report.value("average_sleep_hours").toDouble(), 0, 'f', 1)
                        .arg(report.value("weight_change_kg").toDouble(), 0, 'f', 1)
                        .arg(report.value("meals_logged").toInt())
                        .arg(report.value("steps_total").toInt())
                        .arg(report.value("water_ml_today").toInt())
                        .arg(report.value("health_score").toInt())
                        .arg(streak.value("current").toInt())
                        .arg(streak.value("best").toInt())
                        .arg(report.value("comparison").toObject().value("previous_start").toString(),
                             report.value("comparison").toObject().value("previous_end").toString())
                        .arg(report.value("comparison").toObject().value("exercise_minutes_change").toInt())
                        .arg(report.value("comparison").toObject().value("weight_change_kg").toDouble(), 0, 'f', 1);
                    QMessageBox reportDialog(this);
                    reportDialog.setWindowTitle(QStringLiteral("HealthTracker · report"));
                    reportDialog.setText(reportText);
                    reportDialog.setMinimumWidth(m_compact ? 300 : 420);
                    reportDialog.setMaximumWidth(m_compact ? 360 : 620);
                    QPushButton *saveReport = reportDialog.addButton(
                        QStringLiteral("Export PDF…"), QMessageBox::ActionRole);
                    reportDialog.addButton(QMessageBox::Close);
                    reportDialog.exec();
                    if (reportDialog.clickedButton() == saveReport) {
                        const QString path = QFileDialog::getSaveFileName(
                            this, QStringLiteral("Export PDF report"), QStringLiteral("HealthTracker-%1-%2.pdf")
                                .arg(report.value("period").toString(), report.value("end").toString()),
                            QStringLiteral("PDF files (*.pdf)"));
                        if (!path.isEmpty()) {
                            if (writeReportPdf(report, path))
                                m_status->setText(QStringLiteral("PDF report exported."));
                            else
                                m_status->setText(QStringLiteral("Could not export the PDF report."));
                        }
                    }
                } else if (path == QStringLiteral("/api/backup")) {
                    if (m_backupExportPath.isEmpty())
                        return;
                    QFile file(m_backupExportPath);
                    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                        file.write(body);
                        file.close();
                        m_status->setText(QStringLiteral("Health data backup saved."));
                    } else {
                        m_status->setText(QStringLiteral("Could not save the backup to that location."));
                    }
                } else if (path == QStringLiteral("/api/history")
                           || path == QStringLiteral("/api/archive")) {
                    showHistoryResults(
                        QJsonDocument::fromJson(body).object(),
                        path == QStringLiteral("/api/archive"),
                        requestQuery.queryItemValue(QStringLiteral("q")),
                        requestQuery.queryItemValue(QStringLiteral("before")));
                } else if (path == QStringLiteral("/api/history.csv")
                           || path == QStringLiteral("/api/archive.csv")) {
                    if (m_historyExportPath.isEmpty())
                        return;
                    QFile file(m_historyExportPath);
                    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)
                        && file.write(body) == body.size()) {
                        file.close();
                        m_historyExportPath.clear();
                        m_status->setText(QStringLiteral("History CSV exported."));
                    } else {
                        m_status->setText(QStringLiteral("Could not save the history CSV."));
                    }
                } else if (path == QStringLiteral("/api/recommendations")) {
                    const QJsonObject result = QJsonDocument::fromJson(body).object();
                    QMessageBox::information(this, QStringLiteral("Takoyo · wellness ideas"),
                        result.value("recommendation").toString());
                    get(QStringLiteral("/api/dashboard"));
                } else {
                    const QJsonDocument document = QJsonDocument::fromJson(body);
                    if (document.isObject()) {
                        const QJsonObject updatedDashboard = document.object();
                        if (updatedDashboard != m_dashboard) {
                            const bool initialLoad = m_dashboard.isEmpty();
                            const QString previousTheme = m_dashboard.value("theme").toString();
                            m_dashboard = updatedDashboard;
                            if (initialLoad) {
                                renderDashboard(true);
                            } else {
                                if (previousTheme != m_dashboard.value("theme").toString())
                                    applyTheme();
                                updateActivePageInPlace();
                            }
                        }
                        m_status->setText(path == QStringLiteral("/api/data/delete")
                            ? QStringLiteral("Local health data and its recovery snapshot were deleted.")
                            : QStringLiteral("All set · your data stays on this device"));
                    }
                }
            } else if (path == QStringLiteral("/api/health") && m_retryCount++ < 40) {
                QTimer::singleShot(250, this, [this] { get(QStringLiteral("/api/health")); });
            } else {
                const QJsonDocument errorDocument = QJsonDocument::fromJson(body);
                const QString error = errorDocument.object().value("error").toString();
                const QString prefix = path == QStringLiteral("/api/recommendations")
                    ? QStringLiteral("Local AI unavailable")
                    : path == QStringLiteral("/api/data/delete")
                        ? QStringLiteral("Could not delete health data")
                        : QStringLiteral("Could not save");
                m_status->setText(error.isEmpty()
                    ? QStringLiteral("Could not load the local health service. Close and reopen the app to retry.")
                    : QStringLiteral("%1: %2").arg(prefix, error));
            }
            if (queuedPost) {
                m_postInFlight = false;
                m_activePostPath.clear();
                QTimer::singleShot(0, this, [this] { sendNextPost(); });
            }
        });
        m_reminderTimer = new QTimer(this);
        m_reminderTimer->setInterval(30000);
        connect(m_reminderTimer, &QTimer::timeout, this, [this] { checkReminders(); });
        m_reminderTimer->start();
        startBackend();
    }

protected:
    int columnsForWidth(int value) const
    {
        return value < 560 ? 1 : value < 1040 ? 2 : 3;
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        const bool compact = width() < 560;
        const int columns = columnsForWidth(width());
        if (compact != m_compact || columns != m_gridColumnCount) {
            m_compact = compact;
            m_gridColumnCount = columns;
            if (m_rootLayout) {
                m_rootLayout->setContentsMargins(
                    m_compact ? 12 : 24, m_compact ? 12 : 20,
                    m_compact ? 12 : 24, m_compact ? 12 : 18);
            }
            updateNavigationAppearance();
            if (m_scroll && !m_dashboard.isEmpty())
                renderDashboard(false);
        }
    }

    void closeEvent(QCloseEvent *event) override
    {
        if (m_backend->state() != QProcess::NotRunning) {
            if (m_port && !m_shutdownToken.isEmpty()) {
                QNetworkRequest request(QUrl(QStringLiteral("http://127.0.0.1:%1/api/shutdown").arg(m_port)));
                request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
                request.setRawHeader("X-HealthTracker-Shutdown", m_shutdownToken.toUtf8());
                QEventLoop waitForShutdown;
                auto *reply = m_network->post(request, QByteArray());
                connect(reply, &QNetworkReply::finished, &waitForShutdown, &QEventLoop::quit);
                QTimer::singleShot(2000, &waitForShutdown, &QEventLoop::quit);
                waitForShutdown.exec();
            }
            if (m_backend->state() != QProcess::NotRunning &&
                !m_backend->waitForFinished(2500)) {
                m_backend->terminate();
                if (!m_backend->waitForFinished(1000))
                    m_backend->kill();
            }
        }
        QWidget::closeEvent(event);
    }

private:
    struct PendingPost {
        QString path;
        QJsonObject body;
    };

    void startBackend()
    {
        QTcpServer probe;
        if (!probe.listen(QHostAddress::LocalHost, 0)) {
            m_status->setText(QStringLiteral("Could not reserve a local port for the health service."));
            return;
        }
        m_port = probe.serverPort();
        probe.close();
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert(QStringLiteral("HEALTH_TRACKER_PORT"), QString::number(m_port));
        m_shutdownToken = QUuid::createUuid().toString(QUuid::WithoutBraces);
        environment.insert(QStringLiteral("HEALTH_TRACKER_SHUTDOWN_TOKEN"), m_shutdownToken);
        m_backend->setProcessEnvironment(environment);
        const QString appDirectory = QCoreApplication::applicationDirPath();
        QString bundledBackend = QDir(appDirectory).filePath(
            QStringLiteral("HealthTrackerAPI-history.exe"));
        if (!QFileInfo::exists(bundledBackend))
            bundledBackend = QDir(appDirectory).filePath(
                QStringLiteral("HealthTrackerAPI-milestone.exe"));
        if (!QFileInfo::exists(bundledBackend))
            bundledBackend = QDir(appDirectory).filePath(
                QStringLiteral("HealthTrackerAPI.exe"));
        if (QFileInfo::exists(bundledBackend)) {
            m_backend->setWorkingDirectory(appDirectory);
            m_backend->setProgram(bundledBackend);
            m_backend->setArguments({});
        } else {
            m_backend->setWorkingDirectory(QStringLiteral(HEALTH_SOURCE_DIR));
            m_backend->setProgram(qEnvironmentVariable("PYTHON", QStringLiteral("python")));
            m_backend->setArguments({QStringLiteral("-m"), QStringLiteral("backend.health_api")});
        }
        connect(m_backend, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
            m_status->setText(QStringLiteral("Python could not start. Install Python 3.10+ and try again."));
        });
        m_backend->start();
        QTimer::singleShot(300, this, [this] { get(QStringLiteral("/api/health")); });
    }

    void get(const QString &path)
    {
        const QUrl url(QStringLiteral("http://127.0.0.1:%1%2").arg(m_port).arg(path));
        m_network->get(QNetworkRequest(url));
    }

    bool writeReportPdf(const QJsonObject &report, const QString &path)
    {
        QPdfWriter writer(path);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setResolution(96);
        writer.setTitle(QStringLiteral("HealthTracker %1 report").arg(report.value("period").toString()));

        const QJsonObject comparison = report.value("comparison").toObject();
        const QJsonObject chart = report.value("chart").toObject();
        const QJsonObject exercise = chart.value("exercise_minutes").toObject();
        const QJsonObject sleep = chart.value("sleep_hours").toObject();
        const QJsonObject steps = chart.value("steps").toObject();
        const QJsonArray dates = chart.value("dates").toArray();
        const int first = qMax(0, dates.size() - 31);
        int maxExercise = 1;
        int maxSteps = 1;
        QString chartRows;
        for (int i = first; i < dates.size(); ++i) {
            const QString day = dates.at(i).toString();
            maxExercise = qMax(maxExercise, exercise.value(day).toInt());
            maxSteps = qMax(maxSteps, steps.value(day).toInt());
        }
        for (int i = first; i < dates.size(); ++i) {
            const QString day = dates.at(i).toString();
            const int exerciseValue = exercise.value(day).toInt();
            const int stepsValue = steps.value(day).toInt();
            const int exerciseWidth = exerciseValue * 240 / maxExercise;
            const int stepsWidth = stepsValue * 240 / maxSteps;
            const double sleepValue = sleep.value(day).toDouble();
            chartRows += QStringLiteral(
                "<tr><td>%1</td><td>%2 min <table width='250' cellspacing='0'><tr>"
                "<td width='%3' bgcolor='#536ff0' height='8'></td><td></td></tr></table></td>"
                "<td>%4 steps <table width='250' cellspacing='0'><tr>"
                "<td width='%5' bgcolor='#25a783' height='8'></td><td></td></tr></table></td>"
                "<td>%6 h</td></tr>")
                .arg(day).arg(exerciseValue).arg(exerciseWidth)
                .arg(stepsValue).arg(stepsWidth).arg(sleepValue, 0, 'f', 1);
        }
        const QString html = QStringLiteral(
            "<html><body style='font-family:Segoe UI,sans-serif;color:#10233c;font-size:10pt'>"
            "<h1 style='color:#536ff0'>HealthTracker · %1 report</h1>"
            "<p><b>Period:</b> %2 to %3</p>"
            "<table width='100%' cellspacing='6'><tr>"
            "<td bgcolor='#e8efff'><b>Exercise</b><br>%4 sessions · %5 min · %6 kcal</td>"
            "<td bgcolor='#e7f7f3'><b>Average sleep</b><br>%7 h</td>"
            "<td bgcolor='#fff0ec'><b>Weight change</b><br>%8 kg</td></tr>"
            "<tr><td bgcolor='#e8efff'><b>Steps recorded</b><br>%9</td>"
            "<td bgcolor='#e7f7f3'><b>Meals logged</b><br>%10</td>"
            "<td bgcolor='#fff0ec'><b>Health score</b><br>%11 / 100</td></tr></table>"
            "<h2>Compared with %12 to %13</h2>"
            "<p>Exercise minutes: %14 · Weight trend difference: %15 kg</p>"
            "<p>Water today: %16 mL · Streak: %17 days (best %18)</p>"
            "<h2>Daily activity chart</h2>"
            "<table width='100%' cellspacing='4'><tr bgcolor='#dce6f8'>"
            "<th align='left'>Date</th><th align='left'>Exercise</th>"
            "<th align='left'>Steps</th><th align='left'>Sleep</th></tr>%19</table>"
            "<p style='color:#66758a'>General wellness tracking only; not a medical report or diagnosis.</p>"
            "</body></html>")
            .arg(report.value("period").toString())
            .arg(report.value("start").toString(), report.value("end").toString())
            .arg(report.value("exercise_sessions").toInt())
            .arg(report.value("exercise_minutes").toInt())
            .arg(report.value("exercise_calories").toInt())
            .arg(report.value("average_sleep_hours").toDouble(), 0, 'f', 1)
            .arg(report.value("weight_change_kg").toDouble(), 0, 'f', 1)
            .arg(report.value("steps_total").toInt())
            .arg(report.value("meals_logged").toInt())
            .arg(report.value("health_score").toInt())
            .arg(comparison.value("previous_start").toString(),
                 comparison.value("previous_end").toString())
            .arg(comparison.value("exercise_minutes_change").toInt())
            .arg(comparison.value("weight_change_kg").toDouble(), 0, 'f', 1)
            .arg(report.value("water_ml_today").toInt())
            .arg(report.value("streak").toObject().value("current").toInt())
            .arg(report.value("streak").toObject().value("best").toInt())
            .arg(chartRows);
        QTextDocument document;
        document.setHtml(html);
        document.print(&writer);
        return QFileInfo(path).exists() && QFileInfo(path).size() > 0;
    }

    void exportBackup()
    {
        const QString path = QFileDialog::getSaveFileName(
            this, QStringLiteral("Export health data backup"),
            QStringLiteral("HealthTracker-backup-%1.json")
                .arg(QDate::currentDate().toString(Qt::ISODate)),
            QStringLiteral("HealthTracker backups (*.json)"));
        if (path.isEmpty())
            return;
        m_backupExportPath = path;
        get(QStringLiteral("/api/backup"));
        m_status->setText(QStringLiteral("Preparing a local backup…"));
    }

    void searchHistory()
    {
        bool accepted = false;
        const QString query = QInputDialog::getText(
            this, QStringLiteral("Search health history"),
            QStringLiteral("Search records, notes, meals, and appointments:"),
            QLineEdit::Normal, QString(), &accepted);
        if (!accepted)
            return;
        get(QStringLiteral("/api/history?q=%1&limit=50")
                .arg(QString::fromLatin1(QUrl::toPercentEncoding(query))));
    }

    void browseArchive()
    {
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("Archive · older than"));
        auto *form = new QFormLayout(&dialog);
        auto *before = new QDateEdit(QDate::currentDate().addDays(-30), &dialog);
        before->setCalendarPopup(true);
        before->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
        form->addRow(QStringLiteral("Show records before"), before);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        form->addRow(buttons);
        if (dialog.exec() != QDialog::Accepted)
            return;
        const QString date = before->date().toString(Qt::ISODate);
        get(QStringLiteral("/api/archive?before=%1&limit=50")
                .arg(QString::fromLatin1(QUrl::toPercentEncoding(date))));
    }

    void showHistoryResults(
        const QJsonObject &result, bool archive, const QString &query, const QString &before)
    {
        const QJsonArray items = result.value("items").toArray();
        QStringList lines;
        for (int index = 0; index < items.size() && index < 40; ++index) {
            const QJsonObject item = items.at(index).toObject();
            lines.append(QStringLiteral("%1  ·  %2  ·  %3")
                .arg(item.value("date").toString(),
                     item.value("kind").toString(),
                     item.value("summary").toString()));
        }
        QString details = QStringLiteral("%1 matching records").arg(result.value("total").toInt());
        if (items.isEmpty())
            details += QStringLiteral("\n\nNo records found.");
        else
            details += QStringLiteral("\n\n") + lines.join(QLatin1Char('\n'));
        if (result.value("has_more").toBool())
            details += QStringLiteral("\n\nShowing the 40 newest results. Export includes all matches.");

        QMessageBox dialog(this);
        dialog.setWindowTitle(archive ? QStringLiteral("Archived health records")
                                      : QStringLiteral("Health history"));
        dialog.setTextFormat(Qt::PlainText);
        dialog.setText(details);
        dialog.setMinimumWidth(m_compact ? 300 : 440);
        dialog.setMaximumWidth(m_compact ? 360 : 680);
        auto *exportButton = dialog.addButton(
            QStringLiteral("Export matching CSV…"), QMessageBox::ActionRole);
        dialog.addButton(QMessageBox::Close);
        dialog.exec();
        if (dialog.clickedButton() != exportButton)
            return;

        const QString path = QFileDialog::getSaveFileName(
            this, QStringLiteral("Export health history CSV"),
            QStringLiteral("HealthTracker-history-%1.csv")
                .arg(QDate::currentDate().toString(Qt::ISODate)),
            QStringLiteral("CSV files (*.csv)"));
        if (path.isEmpty())
            return;
        m_historyExportPath = path;
        const QString filter = archive
            ? QStringLiteral("/api/archive.csv?before=%1").arg(
                  QString::fromLatin1(QUrl::toPercentEncoding(before)))
            : QStringLiteral("/api/history.csv?q=%1").arg(
                  QString::fromLatin1(QUrl::toPercentEncoding(query)));
        get(filter);
        m_status->setText(QStringLiteral("Preparing a local history export…"));
    }

    void exportHistoryCsv()
    {
        const QString path = QFileDialog::getSaveFileName(
            this, QStringLiteral("Export all health history"),
            QStringLiteral("HealthTracker-history-%1.csv")
                .arg(QDate::currentDate().toString(Qt::ISODate)),
            QStringLiteral("CSV files (*.csv)"));
        if (path.isEmpty())
            return;
        m_historyExportPath = path;
        get(QStringLiteral("/api/history.csv"));
        m_status->setText(QStringLiteral("Preparing a local history export…"));
    }

    void deleteAllHealthData()
    {
        const auto answer = QMessageBox::warning(
            this, QStringLiteral("Delete all local health data?"),
            QStringLiteral("This clears your profile and all recorded health history, "
                           "then removes the automatic previous-data snapshot. "
                           "This cannot be undone in HealthTracker. Export a backup first if needed."),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
        if (answer != QMessageBox::Yes)
            return;
        post(QStringLiteral("/api/data/delete"), {{QStringLiteral("confirm"), true}});
    }

    void restoreBackup()
    {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("Restore health data"),
            QString(), QStringLiteral("HealthTracker backups (*.json *.bak);;All files (*)"));
        if (path.isEmpty())
            return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(this, QStringLiteral("Restore backup"),
                                 QStringLiteral("Could not read the selected file."));
            return;
        }
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            QMessageBox::warning(this, QStringLiteral("Restore backup"),
                                 QStringLiteral("The selected file is not valid JSON."));
            return;
        }
        const auto answer = QMessageBox::warning(
            this, QStringLiteral("Replace local health data?"),
            QStringLiteral("Restoring replaces the current data on this device. "
                           "A previous-data recovery file is kept automatically. Continue?"),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
        if (answer != QMessageBox::Yes)
            return;
        post(QStringLiteral("/api/backup/restore"), document.object());
    }

    void requestCustomReport()
    {
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("Custom report range"));
        auto *form = new QFormLayout(&dialog);
        auto *start = new QDateEdit(QDate::currentDate().addDays(-6), &dialog);
        auto *end = new QDateEdit(QDate::currentDate(), &dialog);
        start->setCalendarPopup(true);
        end->setCalendarPopup(true);
        start->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
        end->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
        form->addRow(QStringLiteral("Start date"), start);
        form->addRow(QStringLiteral("End date"), end);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        form->addRow(buttons);
        if (dialog.exec() != QDialog::Accepted)
            return;
        if (end->date() < start->date()) {
            QMessageBox::warning(this, QStringLiteral("Custom report range"),
                                 QStringLiteral("The end date must be on or after the start date."));
            return;
        }
        get(QStringLiteral("/api/report?period=custom&start=%1&end=%2")
            .arg(start->date().toString(Qt::ISODate), end->date().toString(Qt::ISODate)));
    }

    void post(const QString &path, const QJsonObject &body)
    {
        m_pendingPosts.enqueue({path, body});
        sendNextPost();
    }

    void sendNextPost()
    {
        if (m_postInFlight || m_pendingPosts.isEmpty())
            return;
        const PendingPost next = m_pendingPosts.dequeue();
        m_postInFlight = true;
        m_activePostPath = next.path;
        const QUrl url(QStringLiteral("http://127.0.0.1:%1%2").arg(m_port).arg(next.path));
        QNetworkRequest request(url);
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        m_network->post(request, QJsonDocument(next.body).toJson(QJsonDocument::Compact));
        m_status->setText(QStringLiteral("Saving your update…"));
    }

    void clearSections()
    {
        while (QLayoutItem *item = m_sections->takeAt(0)) {
            if (QWidget *widget = item->widget()) {
                widget->hide();
                delete widget;
            }
            delete item;
        }
        for (int column = 0; column < 3; ++column) {
            m_sections->setColumnStretch(column, 0);
            m_sections->setColumnMinimumWidth(column, 0);
        }
        m_gridNextIndex = 0;
    }

    void restoreScrollAfterLayout(int position)
    {
        m_pendingScrollRestore = qMax(0, position);
        const int generation = ++m_scrollRestoreGeneration;
        const auto restore = [this, generation] {
            if (generation == m_scrollRestoreGeneration)
                applyPendingScrollRestore();
        };
        QTimer::singleShot(0, this, restore);
        QTimer::singleShot(50, this, restore);
    }

    void applyPendingScrollRestore()
    {
        if (m_pendingScrollRestore < 0 || !m_scroll || !m_content)
            return;

        QScrollBar *bar = m_scroll->verticalScrollBar();
        if (bar->maximum() == 0 &&
            m_content->sizeHint().height() > m_scroll->viewport()->height())
            return;

        bar->setValue(qMin(m_pendingScrollRestore, bar->maximum()));
        m_pendingScrollRestore = -1;
    }

    void updateNavigationAppearance()
    {
        const QString padding = m_compact ? QStringLiteral("5px 2px") : QStringLiteral("7px 10px");
        const QString fontSize = m_compact ? QStringLiteral("11px") : QStringLiteral("13px");
        const QString inactive = darkPalette ? QStringLiteral("#253748") : QStringLiteral("#eaf1f5");
        const QString inactiveText = darkPalette ? QStringLiteral("#c1cfdb") : QStringLiteral("#536b7d");
        for (QPushButton *button : m_navButtons) {
            const bool selected = button->text() == m_activePage;
            button->setStyleSheet(QStringLiteral(
                "QPushButton{border:0;border-radius:13px;padding:%1;background:%2;color:%3;font-size:%4;font-weight:700;}"
                "QPushButton:hover{background:%5;color:%6;}")
                .arg(padding,
                     selected ? QStringLiteral("#277fc3") : inactive,
                     selected ? QStringLiteral("white") : inactiveText,
                     fontSize,
                     selected ? QStringLiteral("#206ea9") : inactive,
                     selected ? QStringLiteral("white") : QStringLiteral("#277fc3")));
        }
    }

    void addSection(QWidget *widget, int columnSpan = 1)
    {
        const int columns = qMax(1, m_gridColumnCount);
        const int span = qBound(1, columnSpan, columns);
        int row = m_gridNextIndex / columns;
        int column = m_gridNextIndex % columns;
        if (span == columns && column != 0) {
            ++row;
            column = 0;
        }
        m_sections->addWidget(widget, row, column, 1, span);
        m_gridNextIndex = span == columns ? (row + 1) * columns : m_gridNextIndex + 1;
        for (int index = 0; index < columns; ++index)
            m_sections->setColumnStretch(index, 1);
    }

    void animateProgress(QProgressBar *bar, int target)
    {
        target = qBound(bar->minimum(), target, bar->maximum());
        if (bar->value() == target)
            return;
        for (QVariantAnimation *previous : bar->findChildren<QVariantAnimation *>())
            previous->stop();
        auto *animation = new QVariantAnimation(bar);
        animation->setDuration(450);
        animation->setStartValue(bar->value());
        animation->setEndValue(target);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        connect(animation, &QVariantAnimation::valueChanged, bar, [bar](const QVariant &value) {
            bar->setValue(value.toInt());
        });
        animation->start(QAbstractAnimation::DeleteWhenStopped);
    }

    QPushButton *actionButton(const QString &text, const QString &color = QStringLiteral("#277fc3"))
    {
        auto *button = new QPushButton(text);
        button->setProperty("htButtonAccent", color);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(44);
        button->setStyleSheet(QStringLiteral(
            "QPushButton{background:%1;color:white;border:0;border-radius:12px;padding:10px 12px;font-size:14px;font-weight:700;}"
            "QPushButton:hover{background:#206ea9;} QPushButton:pressed{padding-top:12px;padding-bottom:8px;}")
                                  .arg(color));
        return button;
    }

    void applyTheme()
    {
        const bool dark = m_dashboard.value("theme").toString() == QStringLiteral("dark");
        darkPalette = dark;
        const QString background = dark ? QStringLiteral("#101c28") : QStringLiteral("#f2f6f8");
        const QString surface = dark ? QStringLiteral("#182635") : QStringLiteral("#ffffff");
        const QString foreground = dark ? QStringLiteral("#eaf2f8") : QStringLiteral("#172b41");
        const QString muted = dark ? QStringLiteral("#a7b8c8") : QStringLiteral("#607386");
        const QString border = dark ? QStringLiteral("#2a3c4f") : QStringLiteral("#e6edf2");
        const QString scrollbarTrack = dark ? QStringLiteral("#1a2938") : QStringLiteral("#e8eef2");
        const QString scrollbarHandle = dark ? QStringLiteral("#526a7f") : QStringLiteral("#b8c8d4");
        setStyleSheet(QStringLiteral(
            "QWidget{font-family:'Segoe UI';font-size:14px;color:%2;}"
            "QWidget#dashboardRoot{background:%1;}"
            "QScrollArea,QScrollArea QWidget#qt_scrollarea_viewport,QWidget#dashboardContent{background:%1;border:0;}"
            "QLineEdit,QComboBox,QSpinBox,QDoubleSpinBox,QDateEdit,QTextEdit{background:%3;color:%2;border:1px solid %5;border-radius:10px;padding:7px;}"
            "QCheckBox{color:%2;spacing:8px;}"
            "QCalendarWidget QWidget{background:%3;color:%2;}"
            "QScrollBar:vertical{width:8px;background:%4;margin:4px 0;border-radius:4px;}"
            "QScrollBar::handle:vertical{background:%6;border-radius:4px;min-height:40px;}"
            "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;border:0;background:transparent;}"
            "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:%4;border:0;}"
            "QToolTip{background:%3;color:%2;border:1px solid %5;padding:5px;}")
                          .arg(background, foreground, surface, scrollbarTrack, border, scrollbarHandle));
        m_greeting->setStyleSheet(QStringLiteral("font-size:23px;font-weight:700;color:%1;").arg(foreground));
        m_name->setStyleSheet(QStringLiteral("font-size:14px;font-weight:700;color:%1;").arg(
            dark ? muted : QStringLiteral("#607386")));
        m_status->setStyleSheet(QStringLiteral("font-size:12px;color:%1;").arg(muted));
        if (m_content) {
            for (QFrame *frame : m_content->findChildren<QFrame *>()) {
                if (frame->objectName() == QStringLiteral("section")) {
                    frame->setStyleSheet(QStringLiteral(
                        "QFrame#section{background:%1;border:1px solid %2;border-radius:20px;}")
                        .arg(surface, border));
                } else if (frame->objectName() == QStringLiteral("card")) {
                    frame->setStyleSheet(QStringLiteral(
                        "QFrame#card{background:%1;border:1px solid %2;border-radius:18px;}")
                        .arg(dark ? QStringLiteral("#1d2b3a") : QStringLiteral("#ffffff"),
                             dark ? QStringLiteral("#2c4054") : QStringLiteral("#e7edf2")));
                } else if (frame->objectName() == QStringLiteral("todayMealCard")) {
                    frame->setStyleSheet(QStringLiteral(
                        "background:%1;border:1px solid %2;border-radius:14px;")
                        .arg(dark ? QStringLiteral("#243a49") : QStringLiteral("#eef5f7"),
                             dark ? QStringLiteral("#354d5e") : QStringLiteral("#e1ebef")));
                }
            }
            for (QLabel *target : m_content->findChildren<QLabel *>()) {
                if (target->property("htFontSize").isValid()) {
                    const QString color = themedTextColor(
                        target->property("htBaseColor").toString());
                    target->setStyleSheet(QStringLiteral(
                        "font-size:%1px;font-weight:%2;color:%3;background:transparent;")
                        .arg(target->property("htFontSize").toInt())
                        .arg(target->property("htBold").toBool() ? 700 : 400)
                        .arg(color));
                } else if (target->objectName() == QStringLiteral("cardHeading")) {
                    target->setStyleSheet(QStringLiteral(
                        "font-size:15px;font-weight:700;color:%1;").arg(foreground));
                }
            }
            for (QPushButton *button : m_content->findChildren<QPushButton *>()) {
                const QVariant accent = button->property("htButtonAccent");
                if (accent.isValid()) {
                    button->setStyleSheet(QStringLiteral(
                        "QPushButton{background:%1;color:white;border:0;border-radius:12px;padding:10px 12px;font-size:14px;font-weight:700;}"
                        "QPushButton:hover{background:#206ea9;} QPushButton:pressed{padding-top:12px;padding-bottom:8px;}")
                        .arg(accent.toString()));
                } else if (button->objectName().startsWith(QStringLiteral("todayTask_"))) {
                    const bool done = button->text().startsWith(QStringLiteral("✓"));
                    button->setStyleSheet(QStringLiteral(
                        "QPushButton{text-align:left;padding:10px 15px;border:0;border-radius:14px;background:%1;color:white;font-size:14px;font-weight:700;}"
                        "QPushButton:hover{background:#206ea9;}")
                        .arg(done ? QStringLiteral("#277fc3")
                                  : dark ? QStringLiteral("#355469") : QStringLiteral("#69a6ce")));
                } else if (button->objectName().startsWith(QStringLiteral("profileReminder_"))) {
                    const bool enabled = button->text().startsWith(QStringLiteral("ON"));
                    button->setStyleSheet(enabled
                        ? QStringLiteral("QPushButton{background:#277fc3;color:white;border:0;border-radius:12px;padding:10px 12px;font-size:14px;font-weight:700;text-align:left;}")
                        : QStringLiteral("QPushButton{background:%1;color:%2;border:0;border-radius:12px;padding:10px 12px;font-size:14px;font-weight:700;text-align:left;}")
                            .arg(dark ? QStringLiteral("#253b4c") : QStringLiteral("#eaf1f5"),
                                 dark ? QStringLiteral("#c1cfdb") : QStringLiteral("#536b7d")));
                } else if (button->objectName() == QStringLiteral("todayAddWaterButton")) {
                    button->setStyleSheet(QStringLiteral(
                        "QPushButton{background:%1;color:%2;border:0;border-radius:12px;padding:9px;font-size:14px;font-weight:700;}"
                        "QPushButton:hover{background:%3;}")
                        .arg(dark ? QStringLiteral("#294354") : QStringLiteral("#e7f5f8"),
                             dark ? QStringLiteral("#c5eaf2") : QStringLiteral("#27728f"),
                             dark ? QStringLiteral("#34566a") : QStringLiteral("#d9eef3")));
                }
            }
            for (QProgressBar *bar : m_content->findChildren<QProgressBar *>()) {
                if (bar->objectName() == QStringLiteral("todayCaloriesProgress")) {
                    bar->setStyleSheet(QStringLiteral(
                        "QProgressBar{border:0;background:%1;border-radius:9px;}"
                        "QProgressBar::chunk{background:#277fc3;border-radius:9px;}")
                        .arg(dark ? QStringLiteral("#34485b") : QStringLiteral("#e3ebf1")));
                } else if (bar->objectName() == QStringLiteral("todayWaterProgress")) {
                    bar->setStyleSheet(QStringLiteral(
                        "QProgressBar{border:0;background:%1;border-radius:8px;text-align:center;color:%2;}"
                        "QProgressBar::chunk{background:#42b8cf;border-radius:8px;}")
                        .arg(dark ? QStringLiteral("#34485b") : QStringLiteral("#e3f2f5"),
                             dark ? QStringLiteral("#eaf2f8") : QStringLiteral("#172b41")));
                }
            }
            if (auto *calendar = m_content->findChild<QCalendarWidget *>(
                    QStringLiteral("healthCalendar"))) {
                calendar->setStyleSheet(QStringLiteral(
                    "QCalendarWidget QWidget{background:%1;color:%2;}"
                    "QCalendarWidget QToolButton{background:#277fc3;color:white;border-radius:9px;padding:5px;font-size:14px;min-height:32px;}"
                    "QCalendarWidget QAbstractItemView:enabled{background:%1;color:%2;selection-background-color:#277fc3;selection-color:white;font-size:12px;}")
                    .arg(surface, foreground));
            }
            for (QWidget *child : m_content->findChildren<QWidget *>())
                child->update();
        }
        updateNavigationAppearance();
    }

    void checkReminders()
    {
        const QJsonArray reminders = m_dashboard.value("reminders").toArray();
        const QString today = QDate::currentDate().toString(Qt::ISODate);
        const QString now = QTime::currentTime().toString("HH:mm");
        for (const QJsonValue &value : reminders) {
            const QJsonObject reminder = value.toObject();
            const QString id = reminder.value("id").toString();
            if (reminder.value("enabled").toBool() &&
                reminder.value("time").toString() == now &&
                m_lastReminder.value(id) != today) {
                m_lastReminder.insert(id, today);
                m_status->setText(QStringLiteral("Reminder · %1").arg(reminder.value("label").toString()));
                if (id == QStringLiteral("medication")) {
                    auto *notice = new QMessageBox(
                        QMessageBox::Information, QStringLiteral("Medication reminder"),
                        reminder.value("label").toString(), QMessageBox::Ok, this);
                    notice->setAttribute(Qt::WA_DeleteOnClose);
                    notice->setModal(false);
                    notice->open();
                }
            }
        }
    }

    void record(const QString &kind, const QJsonObject &payload)
    {
        post(QStringLiteral("/api/records/%1").arg(kind), payload);
    }

    bool askNumber(const QString &title, const QString &prompt, double current, double minimum,
                   double maximum, double step, double *value)
    {
        bool accepted = false;
        const double result = QInputDialog::getDouble(
            this, title, prompt, current, minimum, maximum, step, &accepted);
        if (accepted)
            *value = result;
        return accepted;
    }

    bool askText(const QString &title, const QString &prompt, const QString &current, QString *value,
                 bool multiline = false)
    {
        if (multiline) {
            QDialog dialog(this);
            dialog.setWindowTitle(title);
            auto *layout = new QVBoxLayout(&dialog);
            layout->addWidget(new QLabel(prompt));
            auto *editor = new QTextEdit;
            editor->setPlainText(current);
            editor->setMinimumSize(300, 160);
            dialog.resize(340, 280);
            layout->addWidget(editor);
            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
            connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
            connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
            layout->addWidget(buttons);
            if (dialog.exec() == QDialog::Accepted) {
                *value = editor->toPlainText();
                return true;
            }
            return false;
        }
        bool accepted = false;
        const QString result = QInputDialog::getText(this, title, prompt,
                                                     QLineEdit::Normal, current, &accepted);
        if (accepted)
            *value = result;
        return accepted;
    }

    void addWeight()
    {
        double value = m_dashboard.value("profile").toObject().value("weight_kg").toDouble(70);
        if (askNumber(QStringLiteral("Log weight"), QStringLiteral("Weight (kg)"), value, 20, 500, .1, &value))
            record(QStringLiteral("weight"), {{QStringLiteral("weight_kg"), value}});
    }

    void addSteps()
    {
        bool accepted = false;
        const int current = m_dashboard.value("steps").toObject().value("today").toInt();
        const int value = QInputDialog::getInt(this, QStringLiteral("Update steps"),
            QStringLiteral("Steps today"), current, 0, 200000, 100, &accepted);
        if (accepted)
            record(QStringLiteral("steps"), {{QStringLiteral("count"), value}});
    }

    void addExercise()
    {
        QString name;
        if (!askText(QStringLiteral("Log exercise"), QStringLiteral("Activity"), QString(), &name))
            return;
        bool accepted = false;
        const int duration = QInputDialog::getInt(this, QStringLiteral("Log exercise"),
            QStringLiteral("Duration (minutes)"), 30, 1, 1440, 5, &accepted);
        if (!accepted) return;
        const int calories = QInputDialog::getInt(this, QStringLiteral("Log exercise"),
            QStringLiteral("Calories burned (optional)"), 0, 0, 10000, 10, &accepted);
        if (!accepted) return;
        record(QStringLiteral("exercise"), {
            {QStringLiteral("name"), name},
            {QStringLiteral("duration_min"), duration},
            {QStringLiteral("calories"), calories}});
    }

    void addSleep()
    {
        double hours = m_dashboard.value("sleep").toObject().value("today_hours").toDouble(8);
        if (!askNumber(QStringLiteral("Log sleep"), QStringLiteral("Hours slept"), hours, .1, 24, .1, &hours))
            return;
        QString bedtime, wakeTime;
        if (!askText(QStringLiteral("Log sleep"), QStringLiteral("Bedtime (optional, HH:MM)"), QString(), &bedtime) ||
            !askText(QStringLiteral("Log sleep"), QStringLiteral("Wake time (optional, HH:MM)"), QString(), &wakeTime))
            return;
        record(QStringLiteral("sleep"), {
            {QStringLiteral("sleep_hours"), hours},
            {QStringLiteral("bedtime"), bedtime},
            {QStringLiteral("wake_time"), wakeTime}});
    }

    void addMeal()
    {
        QString meal, description;
        if (!askText(QStringLiteral("Log a meal"), QStringLiteral("Meal name"), QStringLiteral("Breakfast"), &meal) ||
            !askText(QStringLiteral("Log a meal"), QStringLiteral("Description (optional)"), QString(), &description))
            return;
        bool accepted = false;
        const int calories = QInputDialog::getInt(this, QStringLiteral("Log a meal"),
            QStringLiteral("Calories"), 400, 0, 10000, 25, &accepted);
        if (accepted)
            record(QStringLiteral("meal"), {{QStringLiteral("meal"), meal},
                {QStringLiteral("description"), description}, {QStringLiteral("calories"), calories}});
    }

    void addMood()
    {
        bool accepted = false;
        const int mood = QInputDialog::getInt(this, QStringLiteral("Mood check-in"),
            QStringLiteral("Mood (1 = low, 5 = great)"), 3, 1, 5, 1, &accepted);
        if (!accepted) return;
        QString note;
        if (!askText(QStringLiteral("Mood check-in"), QStringLiteral("Optional note"), QString(), &note))
            return;
        record(QStringLiteral("mood"), {{QStringLiteral("mood"), mood}, {QStringLiteral("note"), note}});
    }

    void addMedication()
    {
        QString name, dose;
        if (!askText(QStringLiteral("Add medication log"), QStringLiteral("Medication name"), QString(), &name) ||
            !askText(QStringLiteral("Add medication log"), QStringLiteral("Dose (optional)"), QString(), &dose))
            return;
        bool accepted = false;
        const QStringList choices = {QStringLiteral("Taken"), QStringLiteral("Not taken yet")};
        const QString taken = QInputDialog::getItem(this, QStringLiteral("Medication log"),
            QStringLiteral("Status"), choices, 1, false, &accepted);
        if (!accepted) return;
        record(QStringLiteral("medication"), {{QStringLiteral("name"), name},
            {QStringLiteral("dose"), dose}, {QStringLiteral("taken"), taken == choices.first()}});
    }

    void addJournal()
    {
        QString entry;
        if (askText(QStringLiteral("Journal entry"), QStringLiteral("Write a short private note"),
                    QString(), &entry, true) && !entry.trimmed().isEmpty())
            record(QStringLiteral("journal"), {{QStringLiteral("entry"), entry}});
    }

    void addAppointment()
    {
        QString title, date, time, notes;
        if (!askText(QStringLiteral("Add appointment"), QStringLiteral("Appointment"), QString(), &title) ||
            !askText(QStringLiteral("Add appointment"), QStringLiteral("Date (YYYY-MM-DD)"),
                     QDate::currentDate().toString(Qt::ISODate), &date) ||
            !askText(QStringLiteral("Add appointment"), QStringLiteral("Time (optional)"),
                     QString(), &time) ||
            !askText(QStringLiteral("Add appointment"), QStringLiteral("Notes (optional)"),
                     QString(), &notes))
            return;
        record(QStringLiteral("appointment"), {{QStringLiteral("title"), title},
            {QStringLiteral("date"), date}, {QStringLiteral("time"), time},
            {QStringLiteral("notes"), notes}});
    }

    void manageAppointments()
    {
        const QJsonArray appointments = m_dashboard.value("appointments").toArray();
        if (appointments.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("Appointments"),
                                     QStringLiteral("No appointments are recorded yet."));
            return;
        }
        QStringList choices;
        for (const QJsonValue &value : appointments) {
            const QJsonObject item = value.toObject();
            choices.append(QStringLiteral("%1 · %2%3")
                .arg(item.value("date").toString(), item.value("title").toString(),
                     item.value("time").toString().isEmpty()
                         ? QString() : QStringLiteral(" · ") + item.value("time").toString()));
        }
        bool accepted = false;
        const QString selected = QInputDialog::getItem(
            this, QStringLiteral("Manage appointments"), QStringLiteral("Appointment"),
            choices, 0, false, &accepted);
        if (!accepted)
            return;
        const int index = choices.indexOf(selected);
        if (index < 0 || index >= appointments.size())
            return;
        const QJsonObject appointment = appointments.at(index).toObject();
        QMessageBox action(this);
        action.setWindowTitle(QStringLiteral("Appointment"));
        action.setText(selected);
        QPushButton *edit = action.addButton(QStringLiteral("Edit"), QMessageBox::ActionRole);
        QPushButton *remove = action.addButton(QStringLiteral("Delete"), QMessageBox::DestructiveRole);
        action.addButton(QMessageBox::Cancel);
        action.exec();
        if (action.clickedButton() == edit) {
            QString title, date, time, notes;
            if (!askText(QStringLiteral("Edit appointment"), QStringLiteral("Title"),
                         appointment.value("title").toString(), &title) ||
                !askText(QStringLiteral("Edit appointment"), QStringLiteral("Date (YYYY-MM-DD)"),
                         appointment.value("date").toString(), &date) ||
                !askText(QStringLiteral("Edit appointment"), QStringLiteral("Time (optional)"),
                         appointment.value("time").toString(), &time) ||
                !askText(QStringLiteral("Edit appointment"), QStringLiteral("Notes (optional)"),
                         appointment.value("notes").toString(), &notes))
                return;
            post(QStringLiteral("/api/appointments/%1").arg(appointment.value("id").toString()), {
                {QStringLiteral("title"), title}, {QStringLiteral("date"), date},
                {QStringLiteral("time"), time}, {QStringLiteral("notes"), notes}});
        } else if (action.clickedButton() == remove) {
            if (QMessageBox::question(this, QStringLiteral("Delete appointment"),
                    QStringLiteral("Delete “%1”?").arg(appointment.value("title").toString()),
                    QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Yes) {
                post(QStringLiteral("/api/appointments/%1/delete")
                         .arg(appointment.value("id").toString()), {});
            }
        }
    }

    QString appointmentsSummary() const
    {
        const QString today = QDate::currentDate().toString(Qt::ISODate);
        QStringList lines;
        for (const QJsonValue &value : m_dashboard.value("appointments").toArray()) {
            const QJsonObject appointment = value.toObject();
            const QString day = appointment.value("date").toString();
            if (day < today)
                lines.append(QStringLiteral("Overdue · %1 · %2")
                    .arg(day, appointment.value("title").toString()));
            else
                lines.append(QStringLiteral("%1 · %2%3")
                    .arg(day, appointment.value("title").toString(),
                         appointment.value("time").toString().isEmpty()
                             ? QString() : QStringLiteral(" · ") + appointment.value("time").toString()));
        }
        return lines.isEmpty() ? QStringLiteral("No upcoming appointments.")
                               : lines.join(QLatin1Char('\n'));
    }

    QString notificationCenterText() const
    {
        const QString today = QDate::currentDate().toString(Qt::ISODate);
        const QString now = QTime::currentTime().toString("HH:mm");
        QStringList lines;
        for (const QJsonValue &value : m_dashboard.value("reminders").toArray()) {
            const QJsonObject reminder = value.toObject();
            if (!reminder.value("enabled").toBool())
                continue;
            const QString time = reminder.value("time").toString();
            const QString status = time < now ? QStringLiteral(" · due earlier today") : QString();
            lines.append(QStringLiteral("Reminder · %1 at %2%3")
                .arg(reminder.value("label").toString(), time, status));
        }
        for (const QJsonValue &value : m_dashboard.value("appointments").toArray()) {
            const QJsonObject appointment = value.toObject();
            const QString day = appointment.value("date").toString();
            if (day < today)
                lines.append(QStringLiteral("Overdue appointment · %1 · %2")
                    .arg(day, appointment.value("title").toString()));
            else if (day <= QDate::currentDate().addDays(30).toString(Qt::ISODate))
                lines.append(QStringLiteral("Appointment · %1 · %2%3")
                    .arg(day, appointment.value("title").toString(),
                         appointment.value("time").toString().isEmpty()
                             ? QString() : QStringLiteral(" · ") + appointment.value("time").toString()));
        }
        return lines.isEmpty() ? QStringLiteral("No active reminders or upcoming appointments.")
                               : lines.join(QLatin1Char('\n'));
    }

    void editGoals()
    {
        const QJsonObject goals = m_dashboard.value("goals").toObject();
        bool accepted = false;
        QJsonObject update;
        const int steps = QInputDialog::getInt(this, QStringLiteral("Daily goals"),
            QStringLiteral("Steps"), goals.value("steps").toInt(), 1, 100000, 500, &accepted);
        if (!accepted) return;
        update.insert(QStringLiteral("steps"), steps);
        const int water = QInputDialog::getInt(this, QStringLiteral("Daily goals"),
            QStringLiteral("Water (mL)"), goals.value("hydration_ml").toInt(), 250, 10000, 250, &accepted);
        if (!accepted) return;
        update.insert(QStringLiteral("hydration_ml"), water);
        const double sleep = QInputDialog::getDouble(this, QStringLiteral("Daily goals"),
            QStringLiteral("Sleep (hours)"), goals.value("sleep_hours").toDouble(), 1, 24, 1, &accepted);
        if (!accepted) return;
        update.insert(QStringLiteral("sleep_hours"), sleep);
        const int calories = QInputDialog::getInt(this, QStringLiteral("Daily goals"),
            QStringLiteral("Calories burned"), goals.value("calories").toInt(), 1, 15000, 50, &accepted);
        if (accepted) {
            update.insert(QStringLiteral("calories"), calories);
            post(QStringLiteral("/api/goals"), update);
        }
    }

    void editProfile()
    {
        const QJsonObject profile = m_dashboard.value("profile").toObject();
        const QJsonObject user = m_dashboard.value("user").toObject();
        QJsonObject update;
        QString name, blood, allergies, emergency, conditions;
        double height = profile.value("height_cm").toDouble(170);
        double weight = profile.value("weight_kg").toDouble(70);
        if (!askText(QStringLiteral("Profile"), QStringLiteral("Display name"),
                     user.value("name").toString(), &name) ||
            !askNumber(QStringLiteral("Profile"), QStringLiteral("Height (cm)"),
                       height, 80, 250, 1, &height) ||
            !askNumber(QStringLiteral("Profile"), QStringLiteral("Weight (kg)"),
                       weight, 20, 500, .1, &weight) ||
            !askText(QStringLiteral("Emergency information"), QStringLiteral("Blood type (optional)"),
                     profile.value("blood_type").toString(), &blood) ||
            !askText(QStringLiteral("Emergency information"), QStringLiteral("Allergies (optional)"),
                     profile.value("allergies").toString(), &allergies) ||
            !askText(QStringLiteral("Emergency information"), QStringLiteral("Emergency contact (optional)"),
                     profile.value("emergency_contact").toString(), &emergency) ||
            !askText(QStringLiteral("Emergency information"), QStringLiteral("Medical conditions (optional)"),
                     profile.value("medical_conditions").toString(), &conditions))
            return;
        update.insert(QStringLiteral("name"), name);
        update.insert(QStringLiteral("height_cm"), height);
        update.insert(QStringLiteral("weight_kg"), weight);
        update.insert(QStringLiteral("blood_type"), blood);
        update.insert(QStringLiteral("allergies"), allergies);
        update.insert(QStringLiteral("emergency_contact"), emergency);
        update.insert(QStringLiteral("medical_conditions"), conditions);
        post(QStringLiteral("/api/profile"), update);
    }

    QJsonObject reminderById(const QString &id) const
    {
        for (const QJsonValue &value : m_dashboard.value("reminders").toArray()) {
            const QJsonObject reminder = value.toObject();
            if (reminder.value("id").toString() == id)
                return reminder;
        }
        return {};
    }

    void configureReminder(const QJsonObject &reminder)
    {
        if (reminder.isEmpty())
            return;
        const bool enabled = reminder.value("enabled").toBool();
        QMessageBox choice(this);
        choice.setWindowTitle(QStringLiteral("Reminder"));
        choice.setText(QStringLiteral("%1 is currently %2. Turn it on/off or change its scheduled time.")
            .arg(reminder.value("label").toString(),
                 enabled ? QStringLiteral("on") : QStringLiteral("off")));
        QPushButton *toggle = choice.addButton(
            enabled ? QStringLiteral("Turn off") : QStringLiteral("Turn on"),
            QMessageBox::ActionRole);
        QPushButton *changeTime = choice.addButton(QStringLiteral("Change time"),
                                                   QMessageBox::ActionRole);
        choice.addButton(QMessageBox::Cancel);
        choice.exec();
        const bool toggleRequested = choice.clickedButton() == toggle;
        if (!toggleRequested && choice.clickedButton() != changeTime)
            return;
        bool accepted = false;
        const QTime current = QTime::fromString(reminder.value("time").toString(), "HH:mm");
        const QString time = QInputDialog::getText(this, QStringLiteral("Reminder time"),
            QStringLiteral("Time (24-hour HH:MM)"), QLineEdit::Normal,
            current.isValid() ? current.toString("HH:mm") : QStringLiteral("09:00"), &accepted);
        if (!accepted) return;
        if (!QTime::fromString(time, "HH:mm").isValid()) {
            m_status->setText(QStringLiteral("Reminder time must use HH:MM format."));
            return;
        }
        post(QStringLiteral("/api/reminders"), {
            {QStringLiteral("id"), reminder.value("id")},
            {QStringLiteral("time"), time},
            {QStringLiteral("enabled"), toggleRequested ? !enabled : enabled}});
    }

    QString trackerLogText() const
    {
        const QString today = m_dashboard.value("today").toString();
        const QStringList keys = {QStringLiteral("exercise_records"), QStringLiteral("sleep_records"),
            QStringLiteral("weight_records"), QStringLiteral("meal_records"),
            QStringLiteral("mood_records"), QStringLiteral("medications"),
            QStringLiteral("journal_entries"), QStringLiteral("appointments")};
        QStringList summaries;
        for (const QString &key : keys) {
            const QJsonArray records = m_dashboard.value(key).toArray();
            for (int i = records.size() - 1; i >= 0; --i) {
                const QJsonObject item = records.at(i).toObject();
                if (item.value("date").toString() != today) continue;
                if (key == "exercise_records")
                    summaries.append(QStringLiteral("🏃 %1 · %2 min · %3 kcal").arg(item.value("name").toString()).arg(item.value("duration_min").toInt()).arg(item.value("calories").toInt()));
                else if (key == "sleep_records")
                    summaries.append(QStringLiteral("😴 Sleep · %1 hours").arg(item.value("sleep_hours").toDouble(), 0, 'f', 1));
                else if (key == "weight_records")
                    summaries.append(QStringLiteral("⚖ Weight · %1 kg").arg(item.value("weight_kg").toDouble(), 0, 'f', 1));
                else if (key == "meal_records")
                    summaries.append(QStringLiteral("🥗 %1 · %2 kcal").arg(item.value("meal").toString()).arg(item.value("calories").toInt()));
                else if (key == "mood_records")
                    summaries.append(QStringLiteral("🙂 Mood · %1 / 5").arg(item.value("mood").toInt()));
                else if (key == "medications")
                    summaries.append(QStringLiteral("💊 %1 · %2").arg(item.value("name").toString(), item.value("taken").toBool() ? QStringLiteral("taken") : QStringLiteral("logged")));
                else if (key == "journal_entries")
                    summaries.append(QStringLiteral("📓 %1").arg(item.value("entry").toString().left(70)));
                else
                    summaries.append(QStringLiteral("🩺 %1").arg(item.value("title").toString()));
            }
        }
        return summaries.isEmpty()
            ? QStringLiteral("No entries yet. Add your first activity above.")
            : summaries.join(QLatin1Char('\n'));
    }

    void renderTracker()
    {
        const QJsonObject steps = m_dashboard.value("steps").toObject();
        const QJsonObject hydration = m_dashboard.value("hydration").toObject();
        auto *goals = section(QStringLiteral("Daily goals"),
            QStringLiteral("qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #b9f1e9,stop:1 #d9e7ff)"));
        QBoxLayout *goalButtons = m_compact
            ? static_cast<QBoxLayout *>(new QVBoxLayout)
            : static_cast<QBoxLayout *>(new QHBoxLayout);
        const auto addGoalButton = [this, goalButtons](const QString &text, auto callback) {
            auto *button = actionButton(text);
            connect(button, &QPushButton::clicked, this, callback);
            goalButtons->addWidget(button, 1);
        };
        addGoalButton(QStringLiteral("Set goals"), [this] { editGoals(); });
        addGoalButton(QStringLiteral("Update steps"), [this] { addSteps(); });
        addGoalButton(QStringLiteral("+250 mL water"), [this] {
            post(QStringLiteral("/api/hydration"), {{QStringLiteral("amount_ml"), 250}});
        });
        layoutOf(goals)->addLayout(goalButtons);
        auto *goalSummary = label(QStringLiteral("%1 / %2 steps     ·     %3 / %4 mL water     ·     %5 h sleep goal")
            .arg(steps.value("today").toInt()).arg(steps.value("goal").toInt())
            .arg(hydration.value("intake_ml").toInt()).arg(hydration.value("goal_ml").toInt())
            .arg(m_dashboard.value("goals").toObject().value("sleep_hours").toDouble(), 0, 'f', 1),
            15, true, ink);
        goalSummary->setObjectName(QStringLiteral("trackerGoalSummary"));
        layoutOf(goals)->addWidget(goalSummary);
        addSection(goals);

        auto *track = section(QStringLiteral("Track your day"), QStringLiteral("#f1edff"));
        const auto buttons = [this, track](const QStringList &names,
                                           const QVector<std::function<void()>> &actions) {
            if (m_compact) {
                auto *grid = new QGridLayout;
                grid->setSpacing(8);
                for (int i = 0; i < names.size(); ++i) {
                    auto *button = actionButton(names.at(i), QStringLiteral("#277fc3"));
                    connect(button, &QPushButton::clicked, this, [action = actions.at(i)] { action(); });
                    button->setMinimumHeight(44);
                    grid->addWidget(button, i / 2, i % 2);
                }
                layoutOf(track)->addLayout(grid);
                return;
            }
            auto *row = new QHBoxLayout;
            for (int i = 0; i < names.size(); ++i) {
                auto *button = actionButton(names.at(i), QStringLiteral("#277fc3"));
                connect(button, &QPushButton::clicked, this, [action = actions.at(i)] { action(); });
                row->addWidget(button, 1);
            }
            layoutOf(track)->addLayout(row);
        };
        buttons({QStringLiteral("🏃 Exercise"), QStringLiteral("😴 Sleep"), QStringLiteral("⚖ Weight")},
                {[this] { addExercise(); }, [this] { addSleep(); }, [this] { addWeight(); }});
        buttons({QStringLiteral("🥗 Meal"), QStringLiteral("🙂 Mood"), QStringLiteral("💊 Medication")},
                {[this] { addMeal(); }, [this] { addMood(); }, [this] { addMedication(); }});
        buttons({QStringLiteral("📓 Journal"), QStringLiteral("🩺 Appointment")},
                {[this] { addJournal(); }, [this] { addAppointment(); }});
        addSection(track);

        auto *recent = section(QStringLiteral("Today’s log"), QStringLiteral("#fff0ec"));
        auto *log = label(trackerLogText(), 14, false, ink);
        log->setObjectName(QStringLiteral("trackerLogText"));
        log->setWordWrap(true);
        layoutOf(recent)->addWidget(log);
        addSection(recent);
    }

    void renderTrends()
    {
        auto *weight = section(QStringLiteral("Weight trend"), QStringLiteral("#e8efff"));
        const QJsonArray weights = m_dashboard.value("weight_records").toArray();
        auto *weightChart = new WeightTrendChart;
        weightChart->setObjectName(QStringLiteral("weightTrendChart"));
        weightChart->setValues(weights);
        layoutOf(weight)->addWidget(weightChart);
        auto *weightButton = actionButton(QStringLiteral("Log weight"));
        connect(weightButton, &QPushButton::clicked, this, [this] { addWeight(); });
        layoutOf(weight)->addWidget(weightButton);
        const QJsonObject bmi = m_dashboard.value("bmi").toObject();
        const QString category = bmi.value("category").toString();
        const QColor bmiColor = category == "Normal" ? QColor("#22a66f")
            : category == "Underweight" ? QColor("#457be7")
            : category == "Overweight" ? QColor("#d59621") : QColor("#dc554d");
        auto *bmiSummary = label(
            QStringLiteral("BMI  %1  ·  %2").arg(bmi.value("value").toDouble(), 0, 'f', 1)
                .arg(category), 18, true, bmiColor.name());
        bmiSummary->setObjectName(QStringLiteral("trendsBmiSummary"));
        layoutOf(weight)->addWidget(bmiSummary);
        auto *bands = new QHBoxLayout;
        const QString categories[] = {QStringLiteral("Underweight"), QStringLiteral("Normal"),
            QStringLiteral("Overweight"), QStringLiteral("Obese")};
        const QString colors[] = {QStringLiteral("#457be7"), QStringLiteral("#22a66f"),
            QStringLiteral("#d59621"), QStringLiteral("#dc554d")};
        for (int i = 0; i < 4; ++i) {
            auto *band = label(categories[i], 12, true, colors[i]);
            band->setAlignment(Qt::AlignCenter);
            bands->addWidget(band, 1);
        }
        layoutOf(weight)->addLayout(bands);
        layoutOf(weight)->addWidget(label(
            QStringLiteral("BMI is a general screening measure, not a diagnosis."), 12, false, "#68788e"));
        addSection(weight);

        auto *exercise = section(QStringLiteral("Weekly exercise"), QStringLiteral("#e7f7f3"));
        auto *exerciseChart = new ExerciseChart;
        exerciseChart->setObjectName(QStringLiteral("exerciseTrendChart"));
        exerciseChart->setValues(m_dashboard.value("exercise_week").toArray());
        layoutOf(exercise)->addWidget(exerciseChart);
        addSection(exercise);

        auto *food = section(QStringLiteral("Meal calorie distribution"), QStringLiteral("#fff0e8"));
        QBoxLayout *pieRow = m_compact
            ? static_cast<QBoxLayout *>(new QVBoxLayout)
            : static_cast<QBoxLayout *>(new QHBoxLayout);
        auto *pie = new CaloriePie;
        pie->setObjectName(QStringLiteral("caloriePie"));
        pie->setValues(m_dashboard.value("calorie_distribution").toArray());
        pieRow->addWidget(pie);
        auto *legend = new QVBoxLayout;
        const QJsonArray distribution = m_dashboard.value("calorie_distribution").toArray();
        for (const auto &value : distribution) {
            const QJsonObject item = value.toObject();
            legend->addWidget(label(QStringLiteral("%1 · %2 kcal")
                .arg(item.value("meal").toString()).arg(item.value("calories").toInt()), 13, true, ink));
        }
        pieRow->addLayout(legend, 1);
        layoutOf(food)->addLayout(pieRow);
        addSection(food);
    }

    void renderCalendar()
    {
        auto *calendarSection = section(QStringLiteral("Your health calendar"), QStringLiteral("#f1edff"));
        auto *calendar = new QCalendarWidget;
        calendar->setObjectName(QStringLiteral("healthCalendar"));
        calendar->setGridVisible(true);
        calendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
        const QString calendarSurface = darkPalette ? QStringLiteral("#1d2b3a") : QStringLiteral("#ffffff");
        const QString calendarText = darkPalette ? QStringLiteral("#eaf2f8") : QStringLiteral("#172b41");
        calendar->setStyleSheet(QStringLiteral(
            "QCalendarWidget QWidget{background:%1;color:%2;}"
            "QCalendarWidget QToolButton{background:#277fc3;color:white;border-radius:9px;padding:5px;font-size:14px;min-height:32px;}"
            "QCalendarWidget QAbstractItemView:enabled{background:%1;color:%2;selection-background-color:#277fc3;selection-color:white;font-size:12px;}")
                                    .arg(calendarSurface, calendarText));
        const QJsonObject days = m_dashboard.value("calendar_days").toObject();
        for (auto it = days.begin(); it != days.end(); ++it) {
            const QDate date = QDate::fromString(it.key(), Qt::ISODate);
            if (!date.isValid()) continue;
            QTextCharFormat format;
            format.setBackground(QColor("#c8f2e7"));
            format.setForeground(QColor("#125b4d"));
            format.setFontWeight(QFont::Bold);
            calendar->setDateTextFormat(date, format);
        }
        layoutOf(calendarSection)->addWidget(calendar);
        auto *daySummary = label(QString(), 14, false, ink);
        daySummary->setObjectName(QStringLiteral("calendarDaySummary"));
        layoutOf(calendarSection)->addWidget(daySummary);
        auto updateDay = [this, days, daySummary](const QDate &selected) {
            const QString date = selected.toString(Qt::ISODate);
            const QJsonArray events = days.value(date).toArray();
            daySummary->setText(events.isEmpty()
                ? QStringLiteral("%1 · No health entries").arg(date)
                : QStringLiteral("%1 · %2 tracked item(s): %3")
                    .arg(date).arg(events.size(), 0, 10).arg([&events] {
                        QStringList names;
                        for (const auto &event : events) names.append(event.toString());
                        return names.join(QStringLiteral(", "));
                    }()));
        };
        connect(calendar, &QCalendarWidget::clicked, this, updateDay);
        updateDay(QDate::currentDate());
        layoutOf(calendarSection)->addWidget(label(
            QStringLiteral("Upcoming appointments"), 16, true, ink));
        auto *appointmentSummary = label(appointmentsSummary(), 14, false, ink);
        appointmentSummary->setObjectName(QStringLiteral("calendarAppointmentsSummary"));
        layoutOf(calendarSection)->addWidget(appointmentSummary);
        auto *manage = actionButton(QStringLiteral("Manage appointments"));
        connect(manage, &QPushButton::clicked, this, [this] { manageAppointments(); });
        layoutOf(calendarSection)->addWidget(manage);
        layoutOf(calendarSection)->addWidget(label(
            QStringLiteral("Completed goals and logged activities are highlighted. Select a date to review activity."), 12, false, "#68788e"));
        addSection(calendarSection);

        auto *reports = section(QStringLiteral("Reports"), QStringLiteral("#e8efff"));
        auto *reportRow = new QHBoxLayout;
        const QString periods[] = {QStringLiteral("day"), QStringLiteral("week"), QStringLiteral("month")};
        for (const QString &period : periods) {
            auto *button = actionButton(period.left(1).toUpper() + period.mid(1));
            connect(button, &QPushButton::clicked, this, [this, period] {
                get(QStringLiteral("/api/report?period=%1").arg(period));
            });
            reportRow->addWidget(button, 1);
        }
        layoutOf(reports)->addLayout(reportRow);
        auto *customReport = actionButton(QStringLiteral("Custom date range · export PDF"));
        connect(customReport, &QPushButton::clicked, this, [this] { requestCustomReport(); });
        layoutOf(reports)->addWidget(customReport);
        addSection(reports);
    }

    void renderProfile()
    {
        const QJsonObject profile = m_dashboard.value("profile").toObject();
        const QJsonObject user = m_dashboard.value("user").toObject();
        const QJsonObject bmi = m_dashboard.value("bmi").toObject();
        auto *profileSection = section(QStringLiteral("Profile & emergency information"), QStringLiteral("#e8efff"));
        auto *profileName = label(
            QStringLiteral("%1 · Personal metrics").arg(user.value("name").toString()),
            16, true, ink);
        profileName->setObjectName(QStringLiteral("profileName"));
        layoutOf(profileSection)->addWidget(profileName);
        auto *profileMetrics = label(
            QStringLiteral("Height %1   ·   Weight %2")
                .arg(profile.value("height_cm").isDouble()
                         ? QStringLiteral("%1 cm").arg(profile.value("height_cm").toInt())
                         : QStringLiteral("Not set"))
                .arg(profile.value("weight_kg").isDouble()
                         ? QStringLiteral("%1 kg").arg(
                               profile.value("weight_kg").toDouble(), 0, 'f', 1)
                         : QStringLiteral("Not set")),
            14, false, ink);
        profileMetrics->setObjectName(QStringLiteral("profileMetrics"));
        layoutOf(profileSection)->addWidget(profileMetrics);
        const QString category = bmi.value("category").toString();
        const QColor bmiColor = category == "Normal" ? QColor("#18815d")
            : category == "Underweight" ? QColor("#386fc0")
            : category == "Overweight" ? QColor("#a6751b") : QColor("#bd514d");
        auto *profileBmi = label(
            bmi.value("value").isNull()
                ? QStringLiteral("BMI not set")
                : QStringLiteral("BMI %1 · %2")
                    .arg(bmi.value("value").toDouble(), 0, 'f', 1).arg(category),
            15, true, bmiColor.name());
        profileBmi->setObjectName(QStringLiteral("profileBmi"));
        layoutOf(profileSection)->addWidget(profileBmi);
        layoutOf(profileSection)->addWidget(label(
            QStringLiteral("Emergency information"), 16, true, ink));
        const QString emergencyDetails = QStringLiteral(
            "Blood type: %1\nAllergies: %2\nEmergency contact: %3\nMedical conditions: %4")
            .arg(profile.value("blood_type").toString().isEmpty() ? QStringLiteral("Not set") : profile.value("blood_type").toString())
            .arg(profile.value("allergies").toString().isEmpty() ? QStringLiteral("Not set") : profile.value("allergies").toString())
            .arg(profile.value("emergency_contact").toString().isEmpty() ? QStringLiteral("Not set") : profile.value("emergency_contact").toString())
            .arg(profile.value("medical_conditions").toString().isEmpty() ? QStringLiteral("Not set") : profile.value("medical_conditions").toString());
        auto *profileEmergency = label(emergencyDetails, 14, false, ink);
        profileEmergency->setObjectName(QStringLiteral("profileEmergency"));
        layoutOf(profileSection)->addWidget(profileEmergency);
        auto *edit = actionButton(QStringLiteral("Edit profile & emergency details"));
        connect(edit, &QPushButton::clicked, this, [this] { editProfile(); });
        layoutOf(profileSection)->addWidget(edit);
        layoutOf(profileSection)->addWidget(label(
            QStringLiteral("Stored locally on this device. The data file is not encrypted."), 12, false, "#8b5060"));
        addSection(profileSection);

        auto *settings = section(QStringLiteral("Settings & preferences"), QStringLiteral("#e7f7f3"));
        layoutOf(settings)->addWidget(label(QStringLiteral("Appearance"), 16, true, ink));
        auto *theme = actionButton(m_dashboard.value("theme").toString() == "dark"
            ? QStringLiteral("Switch to light mode") : QStringLiteral("Switch to dark mode"));
        theme->setObjectName(QStringLiteral("profileThemeButton"));
        connect(theme, &QPushButton::clicked, this, [this] {
            post(QStringLiteral("/api/theme"), {
                {QStringLiteral("theme"), m_dashboard.value("theme").toString() == "dark"
                    ? QStringLiteral("light") : QStringLiteral("dark")}});
        });
        layoutOf(settings)->addWidget(theme);
        layoutOf(settings)->addWidget(label(QStringLiteral("Reminders"), 16, true, ink));
        layoutOf(settings)->addWidget(label(
                    QStringLiteral("Tap a reminder to toggle it or change its scheduled time."),
                    13, false, "#53637a"));
        for (const QJsonValue &value : m_dashboard.value("reminders").toArray()) {
            const QJsonObject reminder = value.toObject();
                    const bool enabled = reminder.value("enabled").toBool();
                    auto *button = new QPushButton(QStringLiteral("%1  ·  %2  ·  %3")
                        .arg(enabled ? QStringLiteral("ON") : QStringLiteral("OFF"),
                             reminder.value("label").toString(), reminder.value("time").toString()));
            button->setObjectName(QStringLiteral("profileReminder_%1")
                .arg(reminder.value("id").toString()));
                    button->setCursor(Qt::PointingHandCursor);
                    button->setMinimumHeight(44);
                    button->setToolTip(QStringLiteral("Tap to toggle this reminder or change its time."));
                    button->setStyleSheet(enabled
                        ? QStringLiteral("QPushButton{background:#2b8778;color:white;border:0;border-radius:12px;padding:10px 12px;font-size:14px;font-weight:700;text-align:left;}QPushButton:hover{background:#247464;}")
                        : QStringLiteral("QPushButton{background:#dcefe9;color:#22685e;border:0;border-radius:12px;padding:10px 12px;font-size:14px;font-weight:700;text-align:left;}QPushButton:hover{background:#cbe6dd;}"));
            const QString reminderId = reminder.value("id").toString();
            connect(button, &QPushButton::clicked, this, [this, reminderId] {
                configureReminder(reminderById(reminderId));
            });
            layoutOf(settings)->addWidget(button);
        }
        layoutOf(settings)->addWidget(label(
                    QStringLiteral("In-app only; reminders are checked while HealthTracker is running."), 12, false, "#68788e"));
        auto *notificationSection = section(
            QStringLiteral("Notification center"), QStringLiteral("#fff0ec"));
        auto *notificationSummary = label(notificationCenterText(), 14, false, ink);
        notificationSummary->setObjectName(QStringLiteral("profileNotificationCenter"));
        layoutOf(notificationSection)->addWidget(notificationSummary);
        addSection(notificationSection);

        auto *backupSection = section(
            QStringLiteral("Data backup & restore"), QStringLiteral("#e8efff"));
        layoutOf(backupSection)->addWidget(label(
            QStringLiteral("A previous local snapshot is automatically kept beside your health data file. "
                           "Exports and the automatic snapshot are not encrypted."),
            13, false, "#53637a"));
        auto *exportData = actionButton(QStringLiteral("Export backup file"));
        connect(exportData, &QPushButton::clicked, this, [this] { exportBackup(); });
        auto *restoreData = actionButton(QStringLiteral("Restore backup file"));
        connect(restoreData, &QPushButton::clicked, this, [this] { restoreBackup(); });
        layoutOf(backupSection)->addWidget(exportData);
        layoutOf(backupSection)->addWidget(restoreData);
        addSection(backupSection);

        auto *historySection = section(
            QStringLiteral("History & data controls"), QStringLiteral("#fff0ec"));
        layoutOf(historySection)->addWidget(label(
            QStringLiteral("Search records, browse older entries, or export the full history as CSV. "
                           "Deleting clears this profile and removes the recovery snapshot."),
            13, false, "#53637a"));
        auto *searchRecords = actionButton(QStringLiteral("Search health history"));
        connect(searchRecords, &QPushButton::clicked, this, [this] { searchHistory(); });
        layoutOf(historySection)->addWidget(searchRecords);
        auto *archiveRecords = actionButton(QStringLiteral("Browse older records"));
        connect(archiveRecords, &QPushButton::clicked, this, [this] { browseArchive(); });
        layoutOf(historySection)->addWidget(archiveRecords);
        auto *exportHistory = actionButton(QStringLiteral("Export history as CSV"));
        connect(exportHistory, &QPushButton::clicked, this, [this] { exportHistoryCsv(); });
        layoutOf(historySection)->addWidget(exportHistory);
        auto *deleteData = actionButton(
            QStringLiteral("Delete all local health data"), QStringLiteral("#bd514d"));
        connect(deleteData, &QPushButton::clicked, this, [this] { deleteAllHealthData(); });
        layoutOf(historySection)->addWidget(deleteData);
        addSection(historySection);

        addSection(settings);

        auto *privacy = section(QStringLiteral("Privacy & integrations"), QStringLiteral("#fff0ec"));
        layoutOf(privacy)->addWidget(label(
                    QStringLiteral("Your health data is stored in a local JSON file on this device. "
                                   "There is no account or cloud sync; the file is not encrypted."),
                    14, false, ink));
        layoutOf(privacy)->addWidget(label(QStringLiteral("Takoyo local AI"), 16, true, ink));
        layoutOf(privacy)->addWidget(label(
                    QStringLiteral("Optional wellness ideas use Takoyo's authenticated loopback API. "
                                   "Each request asks for consent and sends daily totals only."),
                    14, false, ink));
        auto *aiButton = actionButton(QStringLiteral("Get wellness ideas (optional)"));
        aiButton->setMinimumHeight(44);
        connect(aiButton, &QPushButton::clicked, this, [this] {
            const auto answer = QMessageBox::question(
                this, QStringLiteral("Optional local AI"),
                QStringLiteral("Send today's steps, water, sleep, exercise minutes, and meal count "
                               "to Takoyo's local API on this device for general wellness ideas? "
                               "Your name, emergency details, journal, and medication records are not sent."),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (answer == QMessageBox::Yes)
                post(QStringLiteral("/api/recommendations"), {
                    {QStringLiteral("consent"), true}});
        });
        layoutOf(privacy)->addWidget(aiButton);
        layoutOf(privacy)->addWidget(label(
            QStringLiteral("Not medical advice. Connect Takoyo by setting HEALTHTRACKER_TAKOYO_URL "
                           "and HEALTHTRACKER_TAKOYO_TOKEN. Smartwatch sync and social challenges "
                           "are not connected."), 12, false, "#68788e"));
        addSection(privacy);
    }

    void setPageLabelText(const QString &name, const QString &text)
    {
        if (QLabel *target = m_content->findChild<QLabel *>(name); target && target->text() != text)
            target->setText(text);
    }

    template <typename Widget>
    Widget *findPageWidget(const QString &name) const
    {
        return dynamic_cast<Widget *>(m_content->findChild<QWidget *>(name));
    }

    void updateActivePageInPlace()
    {
        if (m_activePage == QStringLiteral("Today"))
            updateTodayWidgets();
        else if (m_activePage == QStringLiteral("Track"))
            updateTrackerWidgets();
        else if (m_activePage == QStringLiteral("Trends"))
            updateTrendsWidgets();
        else if (m_activePage == QStringLiteral("Calendar"))
            updateCalendarWidgets();
        else if (m_activePage == QStringLiteral("Profile"))
            updateProfileWidgets();
    }

    void updateTodayWidgets()
    {
        const QJsonObject sleep = m_dashboard.value("sleep").toObject();
        const QJsonObject heart = m_dashboard.value("heart_rate").toObject();
        const QJsonObject calories = m_dashboard.value("calories").toObject();
        const QJsonObject steps = m_dashboard.value("steps").toObject();
        const QJsonObject hydration = m_dashboard.value("hydration").toObject();
        const QJsonObject streak = m_dashboard.value("streak").toObject();
        const int calorieGoal = qMax(1, calories.value("goal").toInt());
        const int waterGoal = qMax(1, hydration.value("goal_ml").toInt());
        const int stepsGoal = qMax(1, steps.value("goal").toInt());

        setPageLabelText(QStringLiteral("todaySleepSummary"),
            QStringLiteral("Today · %1 h").arg(sleep.value("today_hours").toDouble(), 0, 'f', 1));
        setPageLabelText(QStringLiteral("todayHeartValue"),
            QStringLiteral("%1 BPM").arg(heart.value("bpm").toInt()));
        setPageLabelText(QStringLiteral("todayCaloriesBurned"),
            QStringLiteral("%1 kcal burned").arg(calories.value("burned").toInt()));
        setPageLabelText(QStringLiteral("todayStepsSummary"),
            QStringLiteral("Today  %1 steps   ·   Goal  %2")
                .arg(steps.value("today").toInt()).arg(stepsGoal));
        setPageLabelText(QStringLiteral("todayHealthScore"),
            QStringLiteral("%1 / 100  ·  %2-day streak")
                .arg(m_dashboard.value("health_score").toInt())
                .arg(streak.value("current").toInt()));
        setPageLabelText(QStringLiteral("todayBestStreak"),
            QStringLiteral("Best streak · %1 days").arg(streak.value("best").toInt()));
        setPageLabelText(QStringLiteral("todayWaterIntake"),
            QStringLiteral("%1 mL").arg(hydration.value("intake_ml").toInt()));
        setPageLabelText(QStringLiteral("todayWaterGoalText"),
            QStringLiteral("of %1 mL daily goal").arg(waterGoal));
        setPageLabelText(QStringLiteral("todayWaterGoalSummary"),
            QStringLiteral("%1 / %2 mL").arg(hydration.value("intake_ml").toInt()).arg(waterGoal));
        setPageLabelText(QStringLiteral("todayStepsGoalSummary"),
            QStringLiteral("%1 / %2 steps").arg(steps.value("today").toInt()).arg(stepsGoal));

        if (auto *chart = findPageWidget<StepsChart>(QStringLiteral("todayStepsChart")))
            chart->setValues(steps.value("week").toArray(), stepsGoal);
        if (auto *avatar = findPageWidget<HealthAvatar>(QStringLiteral("todayHealthAvatar")))
            avatar->setLevel(m_dashboard.value("avatar_level").toInt());
        if (auto *gauge = findPageWidget<CalorieGauge>(QStringLiteral("todayCalorieGauge")))
            gauge->animateToProgress(qBound(0, calories.value("burned").toInt() * 100 / calorieGoal, 100));
        if (auto *bar = m_content->findChild<QProgressBar *>(QStringLiteral("todayCaloriesProgress"))) {
            bar->setRange(0, calorieGoal);
            animateProgress(bar, calories.value("burned").toInt());
        }
        if (auto *drop = findPageWidget<WaterDrop>(QStringLiteral("todayWaterDrop")))
            drop->setProgress(qBound(0, hydration.value("intake_ml").toInt() * 100 / waterGoal, 100));
        if (auto *bar = m_content->findChild<QProgressBar *>(QStringLiteral("todayWaterProgress"))) {
            bar->setRange(0, waterGoal);
            animateProgress(bar, hydration.value("intake_ml").toInt());
        }
        if (auto *ring = findPageWidget<ProgressRing>(QStringLiteral("todayTaskCompletionRing")))
            ring->animateToProgress(m_dashboard.value("task_completion").toInt());
        if (auto *ring = findPageWidget<ProgressRing>(QStringLiteral("todayWaterGoalRing")))
            ring->animateToProgress(hydration.value("intake_ml").toInt() * 100 / waterGoal);
        if (auto *ring = findPageWidget<ProgressRing>(QStringLiteral("todayStepsGoalRing")))
            ring->animateToProgress(steps.value("today").toInt() * 100 / stepsGoal);

        for (const QJsonValue &value : m_dashboard.value("tasks").toArray()) {
            const QJsonObject task = value.toObject();
            auto *button = m_content->findChild<QPushButton *>(
                QStringLiteral("todayTask_%1").arg(task.value("id").toString()));
            if (!button)
                continue;
            const bool done = task.value("done").toBool();
            const QString text = QStringLiteral("%1  %2")
                .arg(done ? QStringLiteral("✓") : QStringLiteral("○"),
                     task.value("label").toString());
            if (button->text() != text)
                button->setText(text);
            const QString style = QStringLiteral(
                "QPushButton{text-align:left;padding:10px 15px;border:0;border-radius:14px;background:%1;color:white;font-size:14px;font-weight:700;}"
                "QPushButton:hover{background:#206ea9;}")
                .arg(done ? QStringLiteral("#277fc3") : QStringLiteral("#69a6ce"));
            if (button->styleSheet() != style)
                button->setStyleSheet(style);
        }
        for (const QJsonValue &value : m_dashboard.value("achievements").toArray()) {
            const QJsonObject achievement = value.toObject();
            auto *badgeLabel = m_content->findChild<QLabel *>(
                QStringLiteral("todayAchievementLabel_%1").arg(achievement.value("id").toString()));
            if (!badgeLabel)
                continue;
            auto *badge = qobject_cast<QFrame *>(badgeLabel->parentWidget());
            if (!badge)
                continue;
            const bool earned = achievement.value("earned").toBool();
            const QString badgeStyle = QStringLiteral(
                "QFrame#card{background:%1;border:1px solid %2;border-radius:16px;}")
                .arg(darkPalette ? QStringLiteral("#243a49")
                                 : earned ? QStringLiteral("#e8f6f1") : QStringLiteral("#f4f7f9"),
                     darkPalette ? QStringLiteral("#354d5e") : QStringLiteral("#e4edf1"));
            if (badge->styleSheet() != badgeStyle)
                badge->setStyleSheet(badgeStyle);
            const QString labelStyle = QStringLiteral(
                "font-size:13px;font-weight:700;color:%1;background:transparent;")
                .arg(darkPalette ? (earned ? QStringLiteral("#b5d9c9") : QStringLiteral("#d7e5ed"))
                                 : earned ? QStringLiteral("#18815d") : QStringLiteral("#7b8490"));
            if (badgeLabel->styleSheet() != labelStyle)
                badgeLabel->setStyleSheet(labelStyle);
        }
    }

    void updateTrackerWidgets()
    {
        const QJsonObject steps = m_dashboard.value("steps").toObject();
        const QJsonObject hydration = m_dashboard.value("hydration").toObject();
        setPageLabelText(QStringLiteral("trackerGoalSummary"),
            QStringLiteral("%1 / %2 steps     ·     %3 / %4 mL water     ·     %5 h sleep goal")
                .arg(steps.value("today").toInt()).arg(steps.value("goal").toInt())
                .arg(hydration.value("intake_ml").toInt()).arg(hydration.value("goal_ml").toInt())
                .arg(m_dashboard.value("goals").toObject().value("sleep_hours").toDouble(), 0, 'f', 1));
        setPageLabelText(QStringLiteral("trackerLogText"), trackerLogText());
    }

    void updateTrendsWidgets()
    {
        const QJsonObject bmi = m_dashboard.value("bmi").toObject();
        const QString category = bmi.value("category").toString();
        const QColor bmiColor = category == "Normal" ? QColor("#22a66f")
            : category == "Underweight" ? QColor("#457be7")
            : category == "Overweight" ? QColor("#d59621") : QColor("#dc554d");
        setPageLabelText(QStringLiteral("trendsBmiSummary"),
            QStringLiteral("BMI  %1  ·  %2").arg(bmi.value("value").toDouble(), 0, 'f', 1).arg(category));
        if (QLabel *summary = m_content->findChild<QLabel *>(QStringLiteral("trendsBmiSummary"))) {
            const QString style = QStringLiteral("font-size:18px;font-weight:700;color:%1;")
                .arg(bmiColor.name());
            if (summary->styleSheet() != style)
                summary->setStyleSheet(style);
        }
        if (auto *chart = findPageWidget<WeightTrendChart>(QStringLiteral("weightTrendChart")))
            chart->setValues(m_dashboard.value("weight_records").toArray());
        if (auto *chart = findPageWidget<ExerciseChart>(QStringLiteral("exerciseTrendChart")))
            chart->setValues(m_dashboard.value("exercise_week").toArray());
        if (auto *chart = findPageWidget<CaloriePie>(QStringLiteral("caloriePie")))
            chart->setValues(m_dashboard.value("calorie_distribution").toArray());
    }

    void updateCalendarWidgets()
    {
        auto *calendar = m_content->findChild<QCalendarWidget *>(QStringLiteral("healthCalendar"));
        auto *summary = m_content->findChild<QLabel *>(QStringLiteral("calendarDaySummary"));
        const QJsonObject days = m_dashboard.value("calendar_days").toObject();
        if (calendar && summary) {
            for (auto it = days.begin(); it != days.end(); ++it) {
                const QDate date = QDate::fromString(it.key(), Qt::ISODate);
                if (!date.isValid())
                    continue;
                QTextCharFormat format;
                format.setBackground(QColor("#c8f2e7"));
                format.setForeground(QColor("#125b4d"));
                format.setFontWeight(QFont::Bold);
                calendar->setDateTextFormat(date, format);
            }
            const QString selected = calendar->selectedDate().toString(Qt::ISODate);
            const QJsonArray events = days.value(selected).toArray();
            QStringList names;
            for (const QJsonValue &event : events)
                names.append(event.toString());
            summary->setText(names.isEmpty()
                ? QStringLiteral("%1 · No health entries").arg(selected)
                : QStringLiteral("%1 · %2 tracked item(s): %3")
                    .arg(selected).arg(names.size()).arg(names.join(QStringLiteral(", "))));
        }
        setPageLabelText(QStringLiteral("calendarAppointmentsSummary"), appointmentsSummary());
    }

    void updateProfileWidgets()
    {
        const QJsonObject profile = m_dashboard.value("profile").toObject();
        const QJsonObject user = m_dashboard.value("user").toObject();
        const QJsonObject bmi = m_dashboard.value("bmi").toObject();
        const QString category = bmi.value("category").toString();
        const QColor bmiColor = category == "Normal" ? QColor("#18815d")
            : category == "Underweight" ? QColor("#386fc0")
            : category == "Overweight" ? QColor("#a6751b") : QColor("#bd514d");
        if (m_name && m_name->text() != user.value("name").toString())
            m_name->setText(user.value("name").toString());
        setPageLabelText(QStringLiteral("profileName"),
            QStringLiteral("%1 · Personal metrics").arg(user.value("name").toString()));
        setPageLabelText(QStringLiteral("profileMetrics"),
            QStringLiteral("Height %1   ·   Weight %2")
                .arg(profile.value("height_cm").isDouble()
                         ? QStringLiteral("%1 cm").arg(profile.value("height_cm").toInt())
                         : QStringLiteral("Not set"))
                .arg(profile.value("weight_kg").isDouble()
                         ? QStringLiteral("%1 kg").arg(
                               profile.value("weight_kg").toDouble(), 0, 'f', 1)
                         : QStringLiteral("Not set")));
        setPageLabelText(QStringLiteral("profileBmi"),
            bmi.value("value").isNull()
                ? QStringLiteral("BMI not set")
                : QStringLiteral("BMI %1 · %2")
                    .arg(bmi.value("value").toDouble(), 0, 'f', 1).arg(category));
        if (QLabel *bmiLabel = m_content->findChild<QLabel *>(QStringLiteral("profileBmi"))) {
            const QString style = QStringLiteral("font-size:15px;font-weight:700;color:%1;")
                .arg(bmiColor.name());
            if (bmiLabel->styleSheet() != style)
                bmiLabel->setStyleSheet(style);
        }
        const QString emergencyDetails = QStringLiteral(
            "Blood type: %1\nAllergies: %2\nEmergency contact: %3\nMedical conditions: %4")
            .arg(profile.value("blood_type").toString().isEmpty() ? QStringLiteral("Not set") : profile.value("blood_type").toString())
            .arg(profile.value("allergies").toString().isEmpty() ? QStringLiteral("Not set") : profile.value("allergies").toString())
            .arg(profile.value("emergency_contact").toString().isEmpty() ? QStringLiteral("Not set") : profile.value("emergency_contact").toString())
            .arg(profile.value("medical_conditions").toString().isEmpty() ? QStringLiteral("Not set") : profile.value("medical_conditions").toString());
        setPageLabelText(QStringLiteral("profileEmergency"), emergencyDetails);

        if (auto *theme = m_content->findChild<QPushButton *>(QStringLiteral("profileThemeButton"))) {
            const QString text = m_dashboard.value("theme").toString() == "dark"
                ? QStringLiteral("Switch to light mode") : QStringLiteral("Switch to dark mode");
            if (theme->text() != text)
                theme->setText(text);
        }
        for (const QJsonValue &value : m_dashboard.value("reminders").toArray()) {
            const QJsonObject reminder = value.toObject();
            const bool enabled = reminder.value("enabled").toBool();
            auto *button = m_content->findChild<QPushButton *>(
                QStringLiteral("profileReminder_%1").arg(reminder.value("id").toString()));
            if (!button)
                continue;
            const QString text = QStringLiteral("%1  ·  %2  ·  %3")
                .arg(enabled ? QStringLiteral("ON") : QStringLiteral("OFF"),
                     reminder.value("label").toString(), reminder.value("time").toString());
            if (button->text() != text)
                button->setText(text);
            const QString style = enabled
                ? QStringLiteral("QPushButton{background:#2b8778;color:white;border:0;border-radius:12px;padding:10px 12px;font-size:14px;font-weight:700;text-align:left;}QPushButton:hover{background:#247464;}")
                : QStringLiteral("QPushButton{background:#dcefe9;color:#22685e;border:0;border-radius:12px;padding:10px 12px;font-size:14px;font-weight:700;text-align:left;}QPushButton:hover{background:#cbe6dd;}");
            if (button->styleSheet() != style)
                button->setStyleSheet(style);
        }
        setPageLabelText(QStringLiteral("profileNotificationCenter"), notificationCenterText());
    }

    void renderDashboard(bool resetScroll = false)
    {
        const int previousScroll = m_scroll ? m_scroll->verticalScrollBar()->value() : 0;
        QWidget *content = m_content;
        content->setUpdatesEnabled(false);
        const auto finishRender = [content] {
            content->setUpdatesEnabled(true);
            content->update();
        };
        const auto restoreScroll = [this, resetScroll, previousScroll] {
            restoreScrollAfterLayout(resetScroll ? 0 : previousScroll);
        };
        clearSections();
        applyTheme();
        if (m_activePage == QStringLiteral("Track")) { renderTracker(); restoreScroll(); finishRender(); return; }
        if (m_activePage == QStringLiteral("Trends")) { renderTrends(); restoreScroll(); finishRender(); return; }
        if (m_activePage == QStringLiteral("Calendar")) { renderCalendar(); restoreScroll(); finishRender(); return; }
        if (m_activePage == QStringLiteral("Profile")) { renderProfile(); restoreScroll(); finishRender(); return; }
        const QJsonObject user = m_dashboard.value("user").toObject();
        m_greeting->setText(user.value("greeting").toString());
        m_name->setText(user.value("name").toString());
        const QJsonObject sleep = m_dashboard.value("sleep").toObject();
        const QJsonObject heart = m_dashboard.value("heart_rate").toObject();
        const QJsonObject calories = m_dashboard.value("calories").toObject();
        const QJsonObject steps = m_dashboard.value("steps").toObject();
        const QJsonObject hydration = m_dashboard.value("hydration").toObject();
        const QJsonArray tasks = m_dashboard.value("tasks").toArray();
        const int taskProgress = m_dashboard.value("task_completion").toInt();

        auto *overview = section(
            QStringLiteral("Health Tracker"),
            QStringLiteral("qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #e1f4f1,stop:1 #e4ecff)"));
        auto *overviewRow = m_compact
            ? static_cast<QBoxLayout *>(new QVBoxLayout)
            : static_cast<QBoxLayout *>(new QHBoxLayout);
        overviewRow->setSpacing(10);

        auto *sleepCard = card(QStringLiteral("Sleep"), QStringLiteral("#a8d4f1"));
        auto *sleepContent = layoutOf(sleepCard);
        auto *legend = label(
            darkPalette
                ? QStringLiteral("<span style='color:#62bfd5'>●</span> Awake&nbsp;&nbsp; "
                                "<span style='color:#287bd1'>●</span> Sleep")
                : QStringLiteral("<span style='color:#607386'>●</span> Awake&nbsp;&nbsp; "
                                 "<span style='color:#287bd1'>●</span> Sleep"),
            11, false, "#071f3e");
        legend->setStyleSheet(QStringLiteral(
            "font-size:12px;color:%1;background:transparent;")
            .arg(darkPalette ? QStringLiteral("#a7b8c8") : QStringLiteral("#607386")));
        sleepContent->addWidget(legend);
        auto *trend = new TrendChart;
        trend->setSeries(sleep.value("labels").toArray(), sleep.value("awake_hours").toArray(),
                         sleep.value("sleep_hours").toArray());
        auto *sleepSummary = label(
            QStringLiteral("Today · %1 h")
                .arg(sleep.value("today_hours").toDouble(), 0, 'f', 1),
            12, true, ink);
        sleepSummary->setObjectName(QStringLiteral("todaySleepSummary"));
        sleepContent->addWidget(sleepSummary);
        sleepContent->addWidget(trend, 1);
        overviewRow->addWidget(sleepCard, 11);

        auto *side = new QVBoxLayout;
        side->setSpacing(9);
        QBoxLayout *stats = m_compact
            ? static_cast<QBoxLayout *>(new QVBoxLayout)
            : static_cast<QBoxLayout *>(new QHBoxLayout);
        stats->setSpacing(9);
        auto *heartCard = card(QStringLiteral("Heart Rate"), QStringLiteral("#a8d1ee"));
        auto *heartLayout = layoutOf(heartCard);
        auto *heartValue = label(QStringLiteral("%1 BPM").arg(heart.value("bpm").toInt()),
                                 21, true, ink);
        heartValue->setObjectName(QStringLiteral("todayHeartValue"));
        heartLayout->addWidget(heartValue, 0, Qt::AlignCenter);
        heartLayout->addWidget(new HeartTrace);
        stats->addWidget(heartCard, 1);

        auto *calorieCard = card(QStringLiteral("Calories"), QStringLiteral("#a7c8ee"));
        auto *calorieLayout = layoutOf(calorieCard);
        auto *calorieGauge = new CalorieGauge;
        calorieGauge->setObjectName(QStringLiteral("todayCalorieGauge"));
        const int calorieGoal = qMax(1, calories.value("goal").toInt());
        const int calorieProgress = qBound(
            0, calories.value("burned").toInt() * 100 / calorieGoal, 100);
        calorieGauge->animateToProgress(calorieProgress);
        calorieLayout->addWidget(calorieGauge, 1, Qt::AlignCenter);
        auto *burned = label(
            QStringLiteral("%1 kcal burned").arg(calories.value("burned").toInt()),
            12, true, ink);
        burned->setObjectName(QStringLiteral("todayCaloriesBurned"));
        burned->setAlignment(Qt::AlignCenter);
        calorieLayout->addWidget(burned);
        stats->addWidget(calorieCard, 1);
        side->addLayout(stats);

        auto *stepsCard = card(QStringLiteral("Steps Taken"), QStringLiteral("#a2c9ee"));
        auto *stepsLayout = layoutOf(stepsCard);
        auto *stepSummary = label(QStringLiteral("Today  %1 steps   ·   Goal  %2")
                                         .arg(steps.value("today").toInt())
                                         .arg(steps.value("goal").toInt()), 12, false, ink);
        stepSummary->setObjectName(QStringLiteral("todayStepsSummary"));
        stepsLayout->addWidget(stepSummary);
        auto *bars = new StepsChart;
        bars->setObjectName(QStringLiteral("todayStepsChart"));
        bars->setValues(steps.value("week").toArray(), steps.value("goal").toInt());
        stepsLayout->addWidget(bars);
        side->addWidget(stepsCard, 1);
        overviewRow->addLayout(side, 13);
        layoutOf(overview)->addLayout(overviewRow);
        addSection(overview, m_gridColumnCount);

        auto *snapshot = section(QStringLiteral("Daily health score"), QStringLiteral("#e8f8f2"));
        QBoxLayout *snapshotRow = m_compact
            ? static_cast<QBoxLayout *>(new QVBoxLayout)
            : static_cast<QBoxLayout *>(new QHBoxLayout);
        auto *avatar = new HealthAvatar;
        avatar->setObjectName(QStringLiteral("todayHealthAvatar"));
        avatar->setLevel(m_dashboard.value("avatar_level").toInt());
        snapshotRow->addWidget(avatar, 0, Qt::AlignCenter);
        auto *scoreInfo = new QVBoxLayout;
        auto *healthScore = label(QStringLiteral("%1 / 100  ·  %2-day streak")
            .arg(m_dashboard.value("health_score").toInt())
            .arg(m_dashboard.value("streak").toObject().value("current").toInt()),
            21, true, ink);
        healthScore->setObjectName(QStringLiteral("todayHealthScore"));
        scoreInfo->addWidget(healthScore);
        scoreInfo->addWidget(label(QStringLiteral(
            "Exercise 30 · Water 20 · Sleep 25 · Meals 25 points. Your avatar brightens as the score rises."),
            12, false, "#53637a"));
        auto *bestStreak = label(QStringLiteral("Best streak · %1 days")
            .arg(m_dashboard.value("streak").toObject().value("best").toInt()), 12, true, ink);
        bestStreak->setObjectName(QStringLiteral("todayBestStreak"));
        scoreInfo->addWidget(bestStreak);
        snapshotRow->addLayout(scoreInfo, 1);
        layoutOf(snapshot)->addLayout(snapshotRow);
        addSection(snapshot);

        auto *activities = section(
            QStringLiteral("Activities"),
            QStringLiteral("qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #e8ebfb,stop:1 #f3e8f7)"));
        QBoxLayout *activityRow = m_compact
            ? static_cast<QBoxLayout *>(new QVBoxLayout)
            : static_cast<QBoxLayout *>(new QHBoxLayout);
        activityRow->setSpacing(12);
        auto *progressCard = card(QString(), QStringLiteral("#aa99e9"));
        auto *progressLayout = layoutOf(progressCard);
        auto *ring = new ProgressRing(QColor("#277fc3"));
        ring->setObjectName(QStringLiteral("todayTaskCompletionRing"));
        ring->animateToProgress(taskProgress);
        progressLayout->addWidget(ring, 0, Qt::AlignCenter);
        progressLayout->addWidget(
            label(QStringLiteral("Tasks\nCompleted"), 24, true, ink), 0, Qt::AlignCenter);
        activityRow->addWidget(progressCard, 11);

        auto *tasksCard = card(QStringLiteral("●  Tasks"), QStringLiteral("transparent"));
        auto *tasksLayout = layoutOf(tasksCard);
        for (const QJsonValue &value : tasks) {
            const QJsonObject task = value.toObject();
            auto *button = new QPushButton(QStringLiteral("%1  %2")
                                               .arg(task.value("done").toBool() ? QStringLiteral("✓") : QStringLiteral("○"),
                                                    task.value("label").toString()));
            button->setCursor(Qt::PointingHandCursor);
            button->setCheckable(false);
            button->setStyleSheet(QStringLiteral(
                "QPushButton{text-align:left;padding:10px 15px;border:0;border-radius:14px;background:%1;color:white;font-size:14px;font-weight:700;}"
                "QPushButton:hover{background:#206ea9;}")
                .arg(task.value("done").toBool() ? "#277fc3" : "#69a6ce"));
            const QString taskId = task.value("id").toString();
            button->setObjectName(QStringLiteral("todayTask_%1").arg(taskId));
            connect(button, &QPushButton::clicked, this, [this, taskId] {
                post(QStringLiteral("/api/tasks/%1/toggle").arg(taskId), {});
            });
            tasksLayout->addWidget(button);
        }
        activityRow->addWidget(tasksCard, 13);
        layoutOf(activities)->addLayout(activityRow);
        addSection(activities);

        auto *body = section(
            QStringLiteral("Body Watch"),
            QStringLiteral("qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #ffe2e1,stop:1 #fff0df)"));
        QBoxLayout *bodyRow = m_compact
            ? static_cast<QBoxLayout *>(new QVBoxLayout)
            : static_cast<QBoxLayout *>(new QHBoxLayout);
        bodyRow->setSpacing(12);

        auto *burnCard = card(QString(), QStringLiteral("#f99c94"));
        auto *burnLayout = layoutOf(burnCard);
        auto *fire = label(QStringLiteral("🔥"), 68);
        fire->setAlignment(Qt::AlignCenter);
        burnLayout->addStretch();
        burnLayout->addWidget(fire);
        burnLayout->addStretch();
        burnLayout->addWidget(label(QStringLiteral("Calories Burned"), 23, true, ink), 0, Qt::AlignCenter);
        auto *calorieBar = new QProgressBar;
        calorieBar->setObjectName(QStringLiteral("todayCaloriesProgress"));
        calorieBar->setRange(0, calorieGoal);
        calorieBar->setValue(0);
        calorieBar->setTextVisible(false);
        calorieBar->setFixedHeight(18);
        calorieBar->setStyleSheet(QStringLiteral(
            "QProgressBar{border:0;background:%1;border-radius:9px;}"
            "QProgressBar::chunk{background:#277fc3;border-radius:9px;}")
            .arg(darkPalette ? QStringLiteral("#34485b") : QStringLiteral("#e3ebf1")));
        burnLayout->addWidget(calorieBar);
        animateProgress(calorieBar, calories.value("burned").toInt());
        bodyRow->addWidget(burnCard, 11);

        auto *bodySide = new QVBoxLayout;
        bodySide->setSpacing(10);
        auto *waterCard = card(QStringLiteral("Hydration"), QStringLiteral("#ffb9ae"));
        auto *waterLayout = layoutOf(waterCard);
        const int consumed = hydration.value("intake_ml").toInt();
        const int waterGoal = hydration.value("goal_ml").toInt();
        auto *waterRow = new QHBoxLayout;
        auto *drop = new WaterDrop;
        drop->setObjectName(QStringLiteral("todayWaterDrop"));
        drop->setProgress(qBound(0, consumed * 100 / qMax(1, waterGoal), 100));
        waterRow->addWidget(drop);
        auto *waterInfo = new QVBoxLayout;
        auto *waterIntake = label(QStringLiteral("%1 mL").arg(consumed), 21, true, ink);
        waterIntake->setObjectName(QStringLiteral("todayWaterIntake"));
        waterInfo->addWidget(waterIntake);
        auto *waterGoalText = label(QStringLiteral("of %1 mL daily goal").arg(waterGoal),
                                    11, false, ink);
        waterGoalText->setObjectName(QStringLiteral("todayWaterGoalText"));
        waterInfo->addWidget(waterGoalText);
        auto *waterProgress = new QProgressBar;
        waterProgress->setObjectName(QStringLiteral("todayWaterProgress"));
        waterProgress->setRange(0, qMax(1, waterGoal));
        waterProgress->setValue(0);
        waterProgress->setFormat(QStringLiteral("%p%"));
        waterProgress->setFixedHeight(17);
        waterProgress->setStyleSheet(QStringLiteral(
            "QProgressBar{border:0;background:%1;border-radius:8px;text-align:center;color:%2;}"
            "QProgressBar::chunk{background:#42b8cf;border-radius:8px;}")
            .arg(darkPalette ? QStringLiteral("#34485b") : QStringLiteral("#e3f2f5"),
                 darkPalette ? QStringLiteral("#eaf2f8") : QStringLiteral("#172b41")));
        waterInfo->addWidget(waterProgress);
        animateProgress(waterProgress, consumed);
        auto *addWater = new QPushButton(QStringLiteral("+  Add 250 mL"));
        addWater->setObjectName(QStringLiteral("todayAddWaterButton"));
        addWater->setStyleSheet(QStringLiteral(
            "QPushButton{background:%1;color:%2;border:0;border-radius:12px;padding:9px;font-size:14px;font-weight:700;}"
            "QPushButton:hover{background:%3;}")
            .arg(darkPalette ? QStringLiteral("#294354") : QStringLiteral("#e7f5f8"),
                 darkPalette ? QStringLiteral("#c5eaf2") : QStringLiteral("#27728f"),
                 darkPalette ? QStringLiteral("#34566a") : QStringLiteral("#d9eef3")));
        addWater->setMinimumHeight(44);
        connect(addWater, &QPushButton::clicked, this, [this] {
            post(QStringLiteral("/api/hydration"), {{QStringLiteral("amount_ml"), 250}});
        });
        waterInfo->addWidget(addWater);
        waterRow->addLayout(waterInfo, 1);
        waterLayout->addLayout(waterRow);
        bodySide->addWidget(waterCard, 3);

        auto *foodCard = card(QString(), QStringLiteral("#ffc0ad"));
        auto *foodRow = new QHBoxLayout;
        foodRow->setSpacing(7);
        const QString mealIcons[] = {
            QStringLiteral("🥑"), QStringLiteral("🥗"), QStringLiteral("🥣")};
        const QJsonArray meals = m_dashboard.value("nutrition").toArray();
        for (int i = 0; i < meals.size(); ++i) {
            const QJsonValue value = meals.at(i);
            const QJsonObject meal = value.toObject();
            auto *mealCard = new QFrame;
            mealCard->setObjectName(QStringLiteral("todayMealCard"));
            mealCard->setStyleSheet(QStringLiteral(
                "background:%1;border:1px solid %2;border-radius:14px;")
                .arg(darkPalette ? QStringLiteral("#243a49") : QStringLiteral("#eef5f7"),
                     darkPalette ? QStringLiteral("#354d5e") : QStringLiteral("#e1ebef")));
            auto *mealLayout = new QVBoxLayout(mealCard);
            mealLayout->setContentsMargins(5, 6, 5, 7);
            auto *icon = label(mealIcons[i % 3], 30);
            icon->setAlignment(Qt::AlignCenter);
            mealLayout->addWidget(icon);
            auto *mealName = label(meal.value("meal").toString(), 12, true, ink);
            mealName->setAlignment(Qt::AlignCenter);
            mealName->setWordWrap(true);
            mealLayout->addWidget(mealName);
            auto *mealCalories = label(QStringLiteral("%1 kcal").arg(meal.value("calories").toInt()),
                                       12, false, ink);
            mealCalories->setAlignment(Qt::AlignCenter);
            mealLayout->addWidget(mealCalories);
            foodRow->addWidget(mealCard, 1);
        }
        layoutOf(foodCard)->addLayout(foodRow);
        bodySide->addWidget(foodCard, 2);
        bodyRow->addLayout(bodySide, 13);
        layoutOf(body)->addLayout(bodyRow);
        addSection(body, m_gridColumnCount);

        auto *goalSection = section(QStringLiteral("Daily goal progress"), QStringLiteral("#eaf1ff"));
        QBoxLayout *goalRow = m_compact
            ? static_cast<QBoxLayout *>(new QVBoxLayout)
            : static_cast<QBoxLayout *>(new QHBoxLayout);
        auto *waterGoalCard = card(QStringLiteral("Water goal"), QStringLiteral("#ffffff"));
        auto *waterGoalRing = new ProgressRing(QColor("#26a6e8"));
        waterGoalRing->setObjectName(QStringLiteral("todayWaterGoalRing"));
        const int waterGoalPercent = hydration.value("intake_ml").toInt() * 100
            / qMax(1, hydration.value("goal_ml").toInt());
        waterGoalRing->animateToProgress(waterGoalPercent);
        layoutOf(waterGoalCard)->addWidget(waterGoalRing, 0, Qt::AlignCenter);
        auto *waterGoalSummary = label(QStringLiteral("%1 / %2 mL")
            .arg(hydration.value("intake_ml").toInt()).arg(hydration.value("goal_ml").toInt()),
            13, true, ink);
        waterGoalSummary->setObjectName(QStringLiteral("todayWaterGoalSummary"));
        layoutOf(waterGoalCard)->addWidget(waterGoalSummary, 0, Qt::AlignCenter);
        goalRow->addWidget(waterGoalCard);

        auto *stepsGoalCard = card(QStringLiteral("Steps goal"), QStringLiteral("#ffffff"));
        auto *stepsGoalRing = new ProgressRing(QColor("#27a57b"));
        stepsGoalRing->setObjectName(QStringLiteral("todayStepsGoalRing"));
        const int stepsPercent = steps.value("today").toInt() * 100
            / qMax(1, steps.value("goal").toInt());
        stepsGoalRing->animateToProgress(stepsPercent);
        layoutOf(stepsGoalCard)->addWidget(stepsGoalRing, 0, Qt::AlignCenter);
        auto *stepsGoalSummary = label(QStringLiteral("%1 / %2 steps")
            .arg(steps.value("today").toInt()).arg(steps.value("goal").toInt()),
            13, true, ink);
        stepsGoalSummary->setObjectName(QStringLiteral("todayStepsGoalSummary"));
        layoutOf(stepsGoalCard)->addWidget(stepsGoalSummary, 0, Qt::AlignCenter);
        goalRow->addWidget(stepsGoalCard);
        layoutOf(goalSection)->addLayout(goalRow);
        auto *goalEdit = actionButton(QStringLiteral("Adjust daily goals"));
        connect(goalEdit, &QPushButton::clicked, this, [this] { editGoals(); });
        layoutOf(goalSection)->addWidget(goalEdit);
        addSection(goalSection);

        auto *achievementSection = section(QStringLiteral("Achievements"), QStringLiteral("#f1edff"));
        QBoxLayout *achievementRow = m_compact
            ? static_cast<QBoxLayout *>(new QVBoxLayout)
            : static_cast<QBoxLayout *>(new QHBoxLayout);
        for (const QJsonValue &value : m_dashboard.value("achievements").toArray()) {
            const QJsonObject achievement = value.toObject();
            auto *badge = card(QStringLiteral("%1\n%2")
                .arg(achievement.value("icon").toString(), achievement.value("label").toString()),
                achievement.value("earned").toBool() ? QStringLiteral("#dff6e9") : QStringLiteral("#f4f4f7"));
            auto *badgeLabel = qobject_cast<QLabel *>(layoutOf(badge)->itemAt(0)->widget());
            badgeLabel->setObjectName(QStringLiteral("todayAchievementLabel_%1")
                .arg(achievement.value("id").toString()));
            badgeLabel->setAlignment(Qt::AlignCenter);
            badgeLabel->setStyleSheet(QStringLiteral(
                "font-size:13px;font-weight:700;color:%1;background:transparent;")
                    .arg(darkPalette
                        ? achievement.value("earned").toBool()
                            ? QStringLiteral("#b5d9c9") : QStringLiteral("#d7e5ed")
                        : achievement.value("earned").toBool()
                            ? QStringLiteral("#18815d") : QStringLiteral("#7b8490")));
            achievementRow->addWidget(badge, 1);
        }
        layoutOf(achievementSection)->addLayout(achievementRow);
        addSection(achievementSection);
        restoreScroll();
        finishRender();
    }

    QNetworkAccessManager *m_network = nullptr;
    QProcess *m_backend = nullptr;
    QLabel *m_greeting = nullptr;
    QLabel *m_name = nullptr;
    QLabel *m_status = nullptr;
    QScrollArea *m_scroll = nullptr;
    QWidget *m_content = nullptr;
    QGridLayout *m_sections = nullptr;
    QVBoxLayout *m_rootLayout = nullptr;
    int m_gridColumnCount = 1;
    int m_gridNextIndex = 0;
    QJsonObject m_dashboard;
    QString m_shutdownToken;
    QString m_activePage = QStringLiteral("Today");
    QVector<QPushButton *> m_navButtons;
    QHash<QString, QString> m_lastReminder;
    QTimer *m_reminderTimer = nullptr;
    QQueue<PendingPost> m_pendingPosts;
    QString m_backupExportPath;
    QString m_historyExportPath;
    QString m_activePostPath;
    bool m_postInFlight = false;
    bool m_compact = false;
    quint16 m_port = 0;
    int m_retryCount = 0;
    int m_pendingScrollRestore = -1;
    int m_scrollRestoreGeneration = 0;
};

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    DashboardWindow window;
    window.show();
    return app.exec();
}
