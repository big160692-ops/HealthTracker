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
#include <QComboBox>
#include <QLocale>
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
#include <QStandardPaths>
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
#include <QToolTip>
#include <QMouseEvent>
#include <QIcon>
#include <QPixmap>
#include <QSvgRenderer>
#include <QGraphicsDropShadowEffect>
#include <cmath>

namespace {

const QString ink = QStringLiteral("#0F172A");
bool darkPalette = false;

// Renders one of the bundled stroke icons (assets/icons/*.svg, shipped as
// Qt resources) tinted with `color`, like the monochrome icon sets in
// modern health apps. Returns a null pixmap if the resource is missing.
QPixmap svgIconPixmap(const QString &name, const QString &color, int size = 24)
{
    QFile file(QStringLiteral(":/icons/%1.svg").arg(name));
    if (!file.open(QIODevice::ReadOnly))
        return QPixmap();
    const QString svg = QString::fromUtf8(file.readAll())
                            .replace(QStringLiteral("__ICON_COLOR__"), color);
    QSvgRenderer renderer(svg.toUtf8());
    if (!renderer.isValid())
        return QPixmap();
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    renderer.render(&painter);
    return pixmap;
}

QIcon svgIcon(const QString &name, const QString &color, int size = 24)
{
    const QPixmap pixmap = svgIconPixmap(name, color, size * 2);
    return pixmap.isNull() ? QIcon() : QIcon(pixmap);
}

QPixmap logoPixmap(int size = 48)
{
    QSvgRenderer renderer(QStringLiteral(":/icons/logo.svg"));
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    renderer.render(&painter);
    return pixmap;
}

// Soft elevation shadow used on cards/panels, matching the layered look of
// contemporary mobile health apps.
void addCardShadow(QWidget *widget)
{
    auto *shadow = new QGraphicsDropShadowEffect(widget);
    shadow->setBlurRadius(26);
    shadow->setOffset(0, 5);
    shadow->setColor(QColor(15, 23, 42, darkPalette ? 90 : 22));
    widget->setGraphicsEffect(shadow);
}

QString themedTextColor(const QString &color)
{
    if (!darkPalette)
        return color;
    if (color == ink || color == QStringLiteral("#1E293B") || color == QStringLiteral("#071f3e")
        || color == QStringLiteral("#17233c"))
        return QStringLiteral("#F1F5F9");
    if (color == QStringLiteral("#53637a") || color == QStringLiteral("#68788e")
        || color == QStringLiteral("#66758a") || color == QStringLiteral("#78839a")
        || color == QStringLiteral("#7b8490") || color == QStringLiteral("#596a80")
        || color == QStringLiteral("#243c5c") || color == QStringLiteral("#64748B")
        || color == QStringLiteral("#607386"))
        return QStringLiteral("#9FB0C3");
    return color;
}

QColor bloodPressureCategoryColor(const QString &category)
{
    if (category == QStringLiteral("Normal"))
        return QColor("#22a66f");
    if (category == QStringLiteral("Elevated"))
        return QColor("#d59621");
    if (category == QStringLiteral("Stage 1"))
        return QColor("#e07b39");
    if (category == QStringLiteral("Stage 2"))
        return QColor("#dc554d");
    if (category == QStringLiteral("Hypertensive crisis"))
        return QColor("#b91c1c");
    return QColor("#7b8490");
}

QString bloodPressureSummaryText(const QJsonObject &bloodPressure)
{
    if (bloodPressure.value(QStringLiteral("systolic")).isNull())
        return QStringLiteral("No blood pressure recorded");
    return QStringLiteral("%1/%2 mmHg · %3")
        .arg(bloodPressure.value(QStringLiteral("systolic")).toInt())
        .arg(bloodPressure.value(QStringLiteral("diastolic")).toInt())
        .arg(bloodPressure.value(QStringLiteral("category")).toString());
}

QFrame *card(const QString &title, const QString &color = QStringLiteral("#ffffff"))
{
    Q_UNUSED(color);
    auto *frame = new QFrame;
    frame->setObjectName(QStringLiteral("card"));
    const QString surface = darkPalette ? QStringLiteral("#14233A") : QStringLiteral("#ffffff");
    const QString border = darkPalette ? QStringLiteral("#24344D") : QStringLiteral("#E3ECF4");
    frame->setStyleSheet(QStringLiteral(
        "QFrame#card{background:%1;border:1px solid %2;border-radius:18px;}")
                             .arg(surface, border));
    addCardShadow(frame);
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(18, 16, 18, 18);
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
    const QString surface = darkPalette ? QStringLiteral("#14233A") : QStringLiteral("#ffffff");
    const QString border = darkPalette ? QStringLiteral("#24344D") : QStringLiteral("#E3ECF4");
    frame->setStyleSheet(QStringLiteral(
        "QFrame#section{background:%1;border:1px solid %2;border-radius:20px;}")
                             .arg(surface, border));
    addCardShadow(frame);
    frame->setObjectName(QStringLiteral("section"));
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(20, 18, 20, 20);
    layout->setSpacing(14);
    layout->addWidget(label(title, 18, true, ink));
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
        p.setPen(QPen(darkPalette ? QColor("#374151") : QColor("#e3ebf1"),
                      13, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 0, 180 * 16);
        p.setPen(QPen(QColor("#2563EB"), 13, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 180 * 16, -m_percent * 180 * 16 / 100);
        p.setPen(QColor(darkPalette ? "#F9FAFB" : "#1E293B"));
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
            p.setPen(darkPalette ? QColor("#374151") : QColor("#dce8f0"));
            p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
                p.setPen(darkPalette ? QColor("#9CA3AF") : QColor("#607386"));
            p.drawText(QRectF(0, y - 9, 27, 18), Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(12 - i * 3));
        }
        drawLine(p, plot, m_awake, QColor("#62bfd5"));
        drawLine(p, plot, m_sleep, QColor("#2563EB"));
        p.setPen(darkPalette ? QColor("#9CA3AF") : QColor("#607386"));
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
    explicit StepsChart(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumHeight(175);
        setMouseTracking(true);
    }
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
        axisFont.setPixelSize(10);
        p.setFont(axisFont);
        const QRectF plot = plotRect();
        const QColor gridColor = darkPalette ? QColor("#4B5563") : QColor("#595959");
        const QColor axisText = darkPalette ? QColor("#9CA3AF") : QColor("#595959");
        const QColor goalColor(QStringLiteral("#F97316"));

        qreal peak = 0;
        for (const auto &value : m_values)
            peak = qMax(peak, value.toObject().value("count").toDouble());
        const qreal rawMax = qMax(qreal(m_goal), peak);
        const qreal tickStep = niceStep(rawMax / 4.0);
        qreal axisMax = qCeil(rawMax / tickStep) * tickStep;
        if (axisMax < rawMax * 1.05)
            axisMax += tickStep;
        const auto yFor = [&plot, axisMax](qreal value) {
            return plot.bottom() - value / axisMax * plot.height();
        };

        p.setFont(axisFont);
        for (qreal tick = 0; tick <= axisMax + tickStep * 0.01; tick += tickStep) {
            const qreal y = yFor(tick);
            p.setPen(QPen(gridColor, 1.2));
            p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
            if (!qFuzzyCompare(tick, qreal(m_goal))) {
                p.setPen(axisText);
                p.drawText(QRectF(0, y - 9, plot.left() - 8, 18),
                           Qt::AlignRight | Qt::AlignVCenter,
                           QStringLiteral("%L1").arg(qRound(tick)));
            }
        }

        const int highlight = highlightIndex();
        const qreal slot = plot.width() / qMax(1, m_values.size());
        for (int i = 0; i < m_values.size(); ++i) {
            const QJsonObject item = m_values.at(i).toObject();
            const qreal count = item.value("count").toDouble();
            if (count > 0) {
                const qreal barHeight = qMax(2.0, count / axisMax * plot.height());
                const qreal barWidth = slot * .62;
                const QRectF bar(plot.left() + i * slot + (slot - barWidth) / 2,
                                 plot.bottom() - barHeight, barWidth, barHeight);
                p.setPen(Qt::NoPen);
                p.setBrush(i == highlight ? QColor("#2216C4") : QColor("#35B6F2"));
                p.drawRoundedRect(bar, 2, 2);
            }
            // Axis labels must never clip: clamp the text box inside the widget,
            // and on narrow charts skip alternate labels (full text is in tooltips).
            const QString text = axisLabel(item);
            const bool sparse = slot < 48;
            if (!sparse || i % 2 == 0 || i == m_values.size() - 1) {
                const QFontMetrics fm(axisFont);
                const qreal textWidth = fm.horizontalAdvance(text);
                const qreal center = plot.left() + i * slot + slot / 2;
                const qreal x = qBound(textWidth / 2, center, qreal(width()) - textWidth / 2);
                p.setPen(axisText);
                p.setFont(axisFont);
                p.drawText(QRectF(x - textWidth / 2, plot.bottom() + 5, textWidth, 18),
                           Qt::AlignCenter, text);
            }
        }
        if (peak <= 0 && !m_values.isEmpty()) {
            p.setPen(axisText);
            p.drawText(plot, Qt::AlignCenter,
                       QStringLiteral("No steps logged for this period"));
        }

        if (!m_values.isEmpty()) {
            // Orange goal line with a pennant flag, as in the reference chart.
            const qreal goalY = yFor(m_goal);
            p.setPen(QPen(goalColor, 2));
            p.drawLine(QPointF(plot.left(), goalY), QPointF(width() - 4, goalY));
            QFont goalFont = axisFont;
            goalFont.setBold(true);
            p.setFont(goalFont);
            p.setPen(goalColor);
            p.drawText(QRectF(0, goalY - 9, plot.left() - 8, 18),
                       Qt::AlignRight | Qt::AlignVCenter,
                       QStringLiteral("%L1").arg(m_goal));
            const qreal flagWidth = 54, flagHeight = 19;
            const qreal flagX = width() - flagWidth - 2;
            QPolygonF flag;
            flag << QPointF(flagX, goalY - flagHeight / 2)
                 << QPointF(flagX + flagWidth, goalY - flagHeight / 2)
                 << QPointF(flagX + flagWidth, goalY + flagHeight / 2)
                 << QPointF(flagX, goalY + flagHeight / 2)
                 << QPointF(flagX + 11, goalY);
            p.setPen(Qt::NoPen);
            p.setBrush(goalColor);
            p.drawPolygon(flag);
            p.setPen(Qt::white);
            p.drawText(QRectF(flagX + 7, goalY - flagHeight / 2, flagWidth - 7, flagHeight),
                       Qt::AlignCenter, QStringLiteral("Goal"));
            p.setFont(axisFont);
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        const int index = barIndexAt(event->pos());
        if (index < 0) {
            QToolTip::hideText();
            QWidget::mouseMoveEvent(event);
            return;
        }
        const QJsonObject item = m_values.at(index).toObject();
        QToolTip::showText(event->globalPosition().toPoint(),
            QStringLiteral("%1 · ").arg(barLabel(item))
                + QStringLiteral("%L1 steps").arg(item.value("count").toInt()));
    }

    void leaveEvent(QEvent *event) override
    {
        QToolTip::hideText();
        QWidget::leaveEvent(event);
    }

private:
    QRectF plotRect() const
    {
        return QRectF(52, 16, qMax(10.0, qreal(width() - 52 - 62)), qMax(10.0, qreal(height() - 44)));
    }

    static qreal niceStep(qreal raw)
    {
        if (raw <= 0)
            return 1;
        const qreal magnitude = std::pow(10.0, std::floor(std::log10(raw)));
        const qreal norm = raw / magnitude;
        const qreal nice = norm <= 1 ? 1 : norm <= 2 ? 2 : norm <= 2.5 ? 2.5 : norm <= 5 ? 5 : 10;
        return nice * magnitude;
    }

    static QString barLabel(const QJsonObject &item)
    {
        // Tooltip text: prefer the full label (e.g. block ranges "12 AM–3 AM").
        const QString label = item.value(QStringLiteral("label")).toString();
        if (!label.isEmpty())
            return label;
        return axisLabel(item);
    }

    static QString axisLabel(const QJsonObject &item)
    {
        const QString axis = item.value(QStringLiteral("axis_label")).toString();
        if (!axis.isEmpty())
            return axis;
        const QString day = item.value(QStringLiteral("day")).toString();
        return day.isEmpty() ? item.value(QStringLiteral("date")).toString().right(5) : day;
    }

    int highlightIndex() const
    {
        for (int i = 0; i < m_values.size(); ++i) {
            if (m_values.at(i).toObject().value(QStringLiteral("current")).toBool())
                return i;
        }
        return m_values.size() - 1;
    }

    int barIndexAt(const QPointF &pos) const
    {
        const QRectF plot = plotRect();
        if (m_values.isEmpty() || !plot.contains(pos))
            return -1;
        const qreal slot = plot.width() / m_values.size();
        const int index = int((pos.x() - plot.left()) / slot);
        return index >= 0 && index < m_values.size() ? index : -1;
    }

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
        p.setPen(QPen(darkPalette ? QColor("#374151") : QColor("#e3ebf1"),
                      25, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 90 * 16, -360 * 16);
        p.setPen(QPen(m_color, 25, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 90 * 16, -m_percent * 360 * 16 / 100);
        p.setPen(darkPalette ? QColor("#F9FAFB") : QColor("#1E293B"));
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
        p.setPen(QPen(QColor("#2563EB"), 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);
    }
};

class BloodPressureChart final : public QWidget {
public:
    explicit BloodPressureChart(QWidget *parent = nullptr) : QWidget(parent) { setMinimumHeight(150); }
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
        axisFont.setPixelSize(11);
        p.setFont(axisFont);
        const QRectF plot(34, 14, width() - 46, height() - 40);
        qreal low = 10000, high = 0;
        bool anyReading = false;
        for (const auto &value : m_values) {
            const QJsonObject item = value.toObject();
            if (item.value(QStringLiteral("systolic")).isNull()
                || item.value(QStringLiteral("diastolic")).isNull())
                continue;
            anyReading = true;
            const qreal systolic = item.value(QStringLiteral("systolic")).toDouble();
            const qreal diastolic = item.value(QStringLiteral("diastolic")).toDouble();
            low = qMin(low, qMin(systolic, diastolic));
            high = qMax(high, qMax(systolic, diastolic));
        }
        if (!anyReading) {
            p.setPen(darkPalette ? QColor("#9CA3AF") : QColor("#68788e"));
            p.drawText(rect(), Qt::AlignCenter,
                       QStringLiteral("Log blood pressure to see your trend"));
            return;
        }
        const qreal range = qMax(qreal(20), high - low);
        const qreal axisLow = low - range * .15;
        const qreal axisHigh = high + range * .15;
        const auto yFor = [&plot, axisLow, axisHigh](qreal value) {
            return plot.bottom() - (value - axisLow) / (axisHigh - axisLow) * plot.height();
        };
        for (int i = 0; i <= 2; ++i) {
            const qreal value = axisHigh - i * (axisHigh - axisLow) / 2;
            const qreal y = yFor(value);
            p.setPen(darkPalette ? QColor("#374151") : QColor("#e3ebf1"));
            p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
            p.setPen(darkPalette ? QColor("#9CA3AF") : QColor("#607386"));
            p.drawText(QRectF(0, y - 9, 30, 18), Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(qRound(value)));
        }
        drawSeries(p, plot, QStringLiteral("systolic"), QColor("#dc554d"), yFor);
        drawSeries(p, plot, QStringLiteral("diastolic"), QColor("#2563EB"), yFor);
        p.setPen(darkPalette ? QColor("#9CA3AF") : QColor("#607386"));
        for (int i = 0; i < m_values.size(); ++i) {
            const qreal x = xFor(plot, i);
            const QJsonObject item = m_values.at(i).toObject();
            const QString day = item.value(QStringLiteral("day")).toString().isEmpty()
                ? item.value(QStringLiteral("date")).toString().right(5)
                : item.value(QStringLiteral("day")).toString();
            const qreal labelLeft = qBound(0.0, x - 20.0, qreal(width() - 40));
            p.drawText(QRectF(labelLeft, plot.bottom() + 6, 40, 18), Qt::AlignCenter, day);
        }
    }

private:
    qreal xFor(const QRectF &plot, int index) const
    {
        return plot.left()
            + (m_values.size() == 1 ? .5 : qreal(index) / qMax(1, m_values.size() - 1)) * plot.width();
    }

    void drawSeries(QPainter &p, const QRectF &plot, const QString &key, const QColor &color,
                    const std::function<qreal(qreal)> &yFor)
    {
        QPainterPath path;
        QVector<QPointF> points;
        bool penDown = false;
        for (int i = 0; i < m_values.size(); ++i) {
            const QJsonValue value = m_values.at(i).toObject().value(key);
            if (value.isNull()) {
                penDown = false;
                continue;
            }
            const QPointF point(xFor(plot, i), yFor(value.toDouble()));
            points.append(point);
            if (!penDown) {
                path.moveTo(point);
                penDown = true;
            } else {
                path.lineTo(point);
            }
        }
        if (points.size() > 1) {
            p.setPen(QPen(color, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            p.drawPath(path);
        }
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        for (const QPointF &point : points)
            p.drawEllipse(point, 4, 4);
    }

    QJsonArray m_values;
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
            p.setPen(darkPalette ? QColor("#9CA3AF") : QColor("#68788e"));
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
            p.setPen(darkPalette ? QColor("#374151") : QColor("#e3ebf1"));
            p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        }
        QPainterPath line;
        for (int i = 0; i < m_values.size(); ++i) {
            const qreal x = plot.left() + (m_values.size() == 1 ? .5 : qreal(i) / (m_values.size() - 1)) * plot.width();
            const qreal weight = m_values.at(i).toObject().value("weight_kg").toDouble();
            const qreal y = plot.bottom() - (weight - low + range * .12) / (range * 1.24) * plot.height();
            if (i == 0) line.moveTo(x, y); else line.lineTo(x, y);
            p.setPen(darkPalette ? QColor("#9CA3AF") : QColor("#607386"));
            const QString date = m_values.at(i).toObject().value("date").toString().right(5);
            p.drawText(QRectF(x - 25, plot.bottom() + 6, 50, 20), Qt::AlignCenter, date);
        }
        p.setPen(QPen(QColor("#2563EB"), 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(line);
        for (int i = 0; i < m_values.size(); ++i) {
            const qreal x = plot.left() + (m_values.size() == 1 ? .5 : qreal(i) / (m_values.size() - 1)) * plot.width();
            const qreal weight = m_values.at(i).toObject().value("weight_kg").toDouble();
            const qreal y = plot.bottom() - (weight - low + range * .12) / (range * 1.24) * plot.height();
            p.setBrush(QColor("#2563EB"));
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
            p.setPen(darkPalette ? QColor("#9CA3AF") : QColor("#607386"));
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
            p.setPen(darkPalette ? QColor("#9CA3AF") : QColor("#68788e"));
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
         m_compact = initialWidth < 560;
        m_gridColumnCount = columnsForWidth(initialWidth);
        setObjectName(QStringLiteral("dashboardRoot"));
        setWindowIcon(QIcon(logoPixmap(64)));
        setStyleSheet(QStringLiteral(
            "QWidget{font-family:'Segoe UI';color:#0F172A;}"
            "QWidget#dashboardRoot{background:#F4F7FA;}"
            "QScrollArea,QScrollArea QWidget#qt_scrollarea_viewport{background:#F4F7FA;border:0;}"
            "QScrollBar:vertical{width:8px;background:#E8EEF3;margin:4px 0;border-radius:4px;}"
            "QScrollBar::handle:vertical{background:#B6C5D3;border-radius:4px;min-height:40px;}"
            "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;border:0;background:transparent;}"
            "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:#E8EEF3;border:0;}"));
        m_network = new QNetworkAccessManager(this);
        m_backend = new QProcess(this);
        auto *root = new QVBoxLayout(this);
        m_rootLayout = root;
        root->setSizeConstraint(QLayout::SetNoConstraint);
        root->setContentsMargins(m_compact ? 12 : 24, m_compact ? 12 : 20,
                                 m_compact ? 12 : 24, m_compact ? 12 : 18);
        root->setSpacing(14);

        auto *header = new QHBoxLayout;
        header->setSpacing(14);
        auto *logoLabel = new QLabel(this);
        logoLabel->setObjectName(QStringLiteral("appLogo"));
        logoLabel->setPixmap(logoPixmap(m_compact ? 38 : 46));
        logoLabel->setFixedSize(m_compact ? 38 : 46, m_compact ? 38 : 46);
        logoLabel->setToolTip(QStringLiteral("HealthTracker"));
        m_profileButton = new QPushButton(QStringLiteral("?"));
        m_profileButton->setObjectName(QStringLiteral("headerProfileButton"));
        m_profileButton->setFixedSize(46, 46);
        m_profileButton->setCursor(Qt::PointingHandCursor);
        m_profileButton->setToolTip(QStringLiteral("Set up or edit your profile"));
        connect(m_profileButton, &QPushButton::clicked, this,
                [this] { showProfileDialog(false); });
        m_logoutButton = new QPushButton(QStringLiteral("Log out"));
        m_logoutButton->setObjectName(QStringLiteral("logoutButton"));
        m_logoutButton->setIcon(svgIcon(QStringLiteral("logout"), QStringLiteral("#64748B"), 18));
        m_logoutButton->setIconSize(QSize(18, 18));
        m_logoutButton->setMinimumHeight(40);
        m_logoutButton->setCursor(Qt::PointingHandCursor);
        m_logoutButton->setToolTip(
            QStringLiteral("Log out — HealthTracker locks until you log in again"));
        connect(m_logoutButton, &QPushButton::clicked, this, [this] {
            // Re-check account status so a cleared-data account correctly
            // shows the "create login" form again instead of the login form.
            m_authenticated = false;
            hide();
            if (qEnvironmentVariableIsSet("HEALTH_TRACKER_SKIP_AUTH")
                && qEnvironmentVariable("HEALTH_TRACKER_SKIP_AUTH") != QStringLiteral("0")) {
                show();
                return;
            }
            get(QStringLiteral("/api/auth/status"));
            // (Rejection inside the status handler quits the app.)
        });
        auto *welcome = new QVBoxLayout;
        m_greeting = label(QStringLiteral("Good Morning"), 23, true, ink);
        m_name = label(QStringLiteral("USER"), 13, true, "#66758a");
        welcome->addWidget(m_greeting);
        welcome->addWidget(m_name);
        welcome->setSpacing(0);
        header->addWidget(logoLabel);
        header->addLayout(welcome);
        header->addStretch();
        header->addWidget(m_logoutButton);
        header->addWidget(m_profileButton);
        root->addLayout(header);

        m_navBar = new QFrame(this);
        m_navBar->setObjectName(QStringLiteral("navBar"));
        auto *navigation = new QHBoxLayout(m_navBar);
        navigation->setContentsMargins(6, 6, 6, 6);
        navigation->setSpacing(4);
        const QString pages[] = {
            QStringLiteral("Today"), QStringLiteral("Track"),
            QStringLiteral("Trends"), QStringLiteral("Calendar"),
            QStringLiteral("Profile")};
        for (const QString &page : pages) {
            auto *button = new QPushButton(page);
            button->setCursor(Qt::PointingHandCursor);
            button->setIconSize(QSize(18, 18));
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
        root->addWidget(m_navBar);

        m_status = label(QStringLiteral("Starting your local dashboard…"), 12, false, "#64748B");
        m_status->setObjectName(QStringLiteral("statusPill"));
        m_status->setAlignment(Qt::AlignLeft);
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
                    get(QStringLiteral("/api/auth/status"));
                } else if (path == QStringLiteral("/api/auth/status")) {
                    const QJsonObject auth = QJsonDocument::fromJson(body).object();
                    const bool skipAuth = qEnvironmentVariableIsSet("HEALTH_TRACKER_SKIP_AUTH")
                        && qEnvironmentVariable("HEALTH_TRACKER_SKIP_AUTH") != QStringLiteral("0");
                    if (skipAuth) {
                        m_authenticated = true;
                        show();
                        get(QStringLiteral("/api/dashboard"));
                    } else if (showLoginDialog(
                                   !auth.value("has_account").toBool(),
                                   auth.value("username").toString())) {
                        show();
                        raise();
                        get(QStringLiteral("/api/dashboard"));
                    } else {
                        // Window was never shown, so close() alone would
                        // leave a hidden process; quit explicitly.
                        close();
                        QCoreApplication::quit();
                    }
                } else if (path == QStringLiteral("/api/auth/login")
                           || path == QStringLiteral("/api/auth/register")) {
                    const QJsonObject auth = QJsonDocument::fromJson(body).object();
                    m_loginUsername = auth.value("username").toString();
                    m_authenticated = true;
                    setWindowTitle(m_loginUsername.isEmpty()
                        ? QStringLiteral("HealthTracker")
                        : QStringLiteral("HealthTracker — %1").arg(m_loginUsername));
                    m_status->setText(QStringLiteral("Welcome%1")
                        .arg(m_loginUsername.isEmpty()
                            ? QString() : QStringLiteral(", ") + m_loginUsername));
                    if (m_loginDialog)
                        m_loginDialog->accept();
                } else if (path == QStringLiteral("/api/auth/update")) {
                    const QJsonObject auth = QJsonDocument::fromJson(body).object();
                    if (!auth.value("username").toString().isEmpty())
                        m_loginUsername = auth.value("username").toString();
                    QJsonObject account = m_dashboard.value("account").toObject();
                    account.insert(QStringLiteral("has_account"), true);
                    account.insert(QStringLiteral("username"), m_loginUsername);
                    m_dashboard.insert(QStringLiteral("account"), account);
                    refreshProfileButton();
                    m_status->setText(
                        QStringLiteral("Login username/password updated."));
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
                                if (!m_onboardingShown && !profileComplete()) {
                                    m_onboardingShown = true;
                                    QTimer::singleShot(0, this,
                                        [this] { showProfileDialog(true); });
                                }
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
            } else if (path.startsWith(QStringLiteral("/api/auth/"))) {
                const QString error = QJsonDocument::fromJson(body).object()
                                          .value(QStringLiteral("error")).toString();
                const QString message = error.isEmpty()
                    ? QStringLiteral("Could not check your login. Please try again.")
                    : error;
                if (m_loginDialog && m_loginDialog->isVisible()) {
                    if (m_loginErrorLabel) {
                        m_loginErrorLabel->setText(message);
                        m_loginErrorLabel->setVisible(true);
                    }
                    for (QWidget *input : m_loginInputs)
                        input->setEnabled(true);
                    if (m_loginPrimaryButton) {
                        m_loginPrimaryButton->setEnabled(true);
                        m_loginPrimaryButton->setText(m_loginPrimaryText);
                    }
                    if (m_loginPasswordEdit)
                        m_loginPasswordEdit->setFocus();
                } else if (path == QStringLiteral("/api/auth/update")) {
                    QMessageBox::warning(this, QStringLiteral("Login details"),
                                         QStringLiteral("Could not update your login details: %1")
                                             .arg(message));
                } else {
                    // Login status could not be loaded; surface the error
                    // instead of leaving a hidden window.
                    show();
                    m_status->setText(message);
                }
            } else {
                const QJsonDocument errorDocument = QJsonDocument::fromJson(body);
                const QString error = errorDocument.object().value("error").toString();
                const QString prefix = path == QStringLiteral("/api/recommendations")
                    ? QStringLiteral("Local AI unavailable")
                    : path == QStringLiteral("/api/data/delete")
                        ? QStringLiteral("Could not delete health data")
                        : QStringLiteral("Could not save");
                if (path == QStringLiteral("/api/health"))
                    show();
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
        if (!m_extractedBackendDir.isEmpty()) {
            QDir(m_extractedBackendDir).removeRecursively();
            m_extractedBackendDir.clear();
        }
        QWidget::closeEvent(event);
    }

private:
    struct PendingPost {
        QString path;
        QJsonObject body;
    };

    QString extractEmbeddedBackend()
    {
#ifdef Q_OS_WIN
        const QString resourcePath = QStringLiteral(":/embedded/HealthTrackerAPI.exe");
        const QString fileName = QStringLiteral("HealthTrackerAPI.exe");
#else
        const QString resourcePath = QStringLiteral(":/embedded/HealthTrackerAPI");
        const QString fileName = QStringLiteral("HealthTrackerAPI");
#endif
        QFile resource(resourcePath);
        if (!resource.open(QIODevice::ReadOnly))
            return {};
        const QString tempRoot = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        if (tempRoot.isEmpty())
            return {};
        const QString dir = QDir(tempRoot).filePath(QStringLiteral("HealthTracker-backend-%1")
            .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
        if (!QDir().mkpath(dir))
            return {};
        const QString target = QDir(dir).filePath(fileName);
        QFile out(target);
        if (!out.open(QIODevice::WriteOnly) || out.write(resource.readAll()) < 0) {
            QDir(dir).removeRecursively();
            return {};
        }
        out.close();
        QFile::setPermissions(target,
            QFileDevice::ReadOwner | QFileDevice::ReadGroup | QFileDevice::ReadOther
            | QFileDevice::WriteOwner | QFileDevice::ExeOwner
            | QFileDevice::ExeGroup | QFileDevice::ExeOther);
        m_extractedBackendDir = dir;
        return target;
    }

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

        QString bundledBackend = extractEmbeddedBackend();
        if (bundledBackend.isEmpty()) {
            // Development fallback: standalone API executable next to this exe.
#ifdef Q_OS_WIN
            const QString siblingName = QStringLiteral("HealthTrackerAPI.exe");
#else
            const QString siblingName = QStringLiteral("HealthTrackerAPI");
#endif
            const QString candidate = QDir(appDirectory).filePath(siblingName);
            if (QFileInfo::exists(candidate) && QFileInfo(candidate).isExecutable())
                bundledBackend = candidate;
        }

        if (!bundledBackend.isEmpty()) {
            m_backend->setWorkingDirectory(appDirectory);
            m_backend->setProgram(bundledBackend);
            m_backend->setArguments({});
        } else {
            // Fall back to running Python module directly
            // Prefer python3 on Unix-like systems
            QString pythonCmd = qEnvironmentVariable("PYTHON");
            if (pythonCmd.isEmpty()) {
#ifdef Q_OS_WIN
                pythonCmd = QStringLiteral("python");
#else
                pythonCmd = QStringLiteral("python3");
#endif
            }
            m_backend->setWorkingDirectory(appDirectory);
            m_backend->setProgram(pythonCmd);
            m_backend->setArguments({QStringLiteral("-m"), QStringLiteral("backend.health_api")});
        }
        connect(m_backend, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
            m_status->setText(QStringLiteral("The embedded health service could not start."));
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
        const int columns = m_sections ? m_sections->columnCount() : 3;
        for (int column = 0; column < columns; ++column) {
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
        const QString padding = m_compact ? QStringLiteral("5px 2px") : QStringLiteral("8px 10px");
        const QString fontSize = m_compact ? QStringLiteral("11px") : QStringLiteral("13px");
        const QString inactiveText = darkPalette ? QStringLiteral("#9FB0C3") : QStringLiteral("#64748B");
        const QString hoverBg = darkPalette ? QStringLiteral("#1E344D") : QStringLiteral("#EEF4FA");
        const QString hoverText = darkPalette ? QStringLiteral("#F1F5F9") : QStringLiteral("#0F172A");
        const QHash<QString, QString> icons = {
            {QStringLiteral("Today"), QStringLiteral("home")},
            {QStringLiteral("Track"), QStringLiteral("track")},
            {QStringLiteral("Trends"), QStringLiteral("trends")},
            {QStringLiteral("Calendar"), QStringLiteral("calendar")},
            {QStringLiteral("Profile"), QStringLiteral("profile")}};
        for (QPushButton *button : m_navButtons) {
            button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            const bool selected = button->text() == m_activePage;
            button->setIcon(svgIcon(icons.value(button->text()),
                                    selected ? QStringLiteral("#FFFFFF") : inactiveText, 18));
            button->setStyleSheet(QStringLiteral(
                "QPushButton{border:0;border-radius:12px;padding:%1;background:%2;color:%3;font-size:%4;font-weight:700;}"
                "QPushButton:hover{background:%5;color:%6;}"
                "QPushButton:focus{outline:0;}")
                .arg(padding,
                     selected ? QStringLiteral("qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #2563EB,stop:1 #0891B2)")
                              : QStringLiteral("transparent"),
                     selected ? QStringLiteral("white") : inactiveText,
                     fontSize,
                     selected ? QStringLiteral("#1D4ED8") : hoverBg,
                     selected ? QStringLiteral("white") : hoverText));
        }
        if (m_navBar) {
            m_navBar->setStyleSheet(QStringLiteral(
                "QFrame#navBar{background:%1;border:1px solid %2;border-radius:16px;}")
                .arg(darkPalette ? QStringLiteral("#14233A") : QStringLiteral("#ffffff"),
                     darkPalette ? QStringLiteral("#24344D") : QStringLiteral("#E3ECF4")));
        }
        if (m_logoutButton) {
            m_logoutButton->setIcon(svgIcon(QStringLiteral("logout"), inactiveText, 18));
            m_logoutButton->setStyleSheet(QStringLiteral(
                "QPushButton{background:%1;border:1px solid %2;border-radius:12px;padding:8px 14px;color:%3;font-size:13px;font-weight:700;}"
                "QPushButton:hover{background:%4;color:%5;}"
                "QPushButton:focus{outline:0;}")
                .arg(darkPalette ? QStringLiteral("#14233A") : QStringLiteral("#ffffff"),
                     darkPalette ? QStringLiteral("#24344D") : QStringLiteral("#E3ECF4"),
                     inactiveText, hoverBg, hoverText));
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

    QPushButton *actionButton(const QString &text, const QString &color = QStringLiteral("#2563EB"))
    {
        auto *button = new QPushButton(text);
        button->setProperty("htButtonAccent", color);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(46);
        const QColor accent(color);
        button->setStyleSheet(QStringLiteral(
            "QPushButton{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 %1,stop:1 %2);color:white;border:0;border-radius:13px;padding:10px 16px;font-size:14px;font-weight:700;}"
            "QPushButton:hover{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 %3,stop:1 %4);}"
            "QPushButton:pressed{padding-top:12px;padding-bottom:8px;}"
            "QPushButton:disabled{background:#CBD5E1;color:#64748B;}"
            "QPushButton:focus{outline:0;}")
                                  .arg(color, QStringLiteral("#0891B2"),
                                       accent.darker(115).name(), accent.darker(115).name()));
        return button;
    }

    void applyTheme()
    {
        const bool dark = m_dashboard.value("theme").toString() == QStringLiteral("dark");
        darkPalette = dark;
        const QString background = dark ? QStringLiteral("#0B1220") : QStringLiteral("#F4F7FA");
        const QString surface = dark ? QStringLiteral("#14233A") : QStringLiteral("#ffffff");
        const QString cardSurface = dark ? QStringLiteral("#14233A") : QStringLiteral("#ffffff");
        const QString foreground = dark ? QStringLiteral("#F1F5F9") : QStringLiteral("#0F172A");
        const QString muted = dark ? QStringLiteral("#9FB0C3") : QStringLiteral("#64748B");
        const QString border = dark ? QStringLiteral("#24344D") : QStringLiteral("#E3ECF4");
        const QString scrollbarTrack = dark ? QStringLiteral("#16283F") : QStringLiteral("#E8EEF3");
        const QString scrollbarHandle = dark ? QStringLiteral("#41607F") : QStringLiteral("#B6C5D3");
        setStyleSheet(QStringLiteral(
            "QWidget{font-family:'Segoe UI';font-size:14px;color:%2;}"
            "QWidget#dashboardRoot,QDialog{background:%1;}"
            "QScrollArea,QScrollArea QWidget#qt_scrollarea_viewport,QWidget#dashboardContent{background:%1;border:0;}"
            "QLabel#statusPill{background:%3;color:%2;border:1px solid %5;border-radius:12px;padding:7px 13px;font-size:12px;}"
            "QLineEdit,QComboBox,QSpinBox,QDoubleSpinBox,QDateEdit,QTextEdit{background:%3;color:%2;border:1px solid %5;border-radius:12px;padding:8px 11px;selection-background-color:#2563EB;selection-color:white;}"
            "QLineEdit:focus,QComboBox:focus,QSpinBox:focus,QDoubleSpinBox:focus,QDateEdit:focus,QTextEdit:focus{border:1px solid #2563EB;}"
            "QLineEdit:disabled,QComboBox:disabled,QSpinBox:disabled,QDoubleSpinBox:disabled{background:%4;color:%7;}"
            "QComboBox::drop-down{border:0;width:26px;}"
            "QSpinBox::up-button,QSpinBox::down-button,QDoubleSpinBox::up-button,QDoubleSpinBox::down-button{width:22px;border:0;background:transparent;}"
            "QCheckBox{color:%2;spacing:8px;background:transparent;}"
            "QCheckBox::indicator{width:19px;height:19px;border:1.5px solid %5;border-radius:6px;background:%3;}"
            "QCheckBox::indicator:checked{background:#2563EB;border:1.5px solid #2563EB;}"
            "QDialogButtonBox QPushButton,QWidget QDialog QPushButton{background:%3;color:%2;border:1px solid %5;border-radius:11px;padding:8px 16px;font-weight:700;}"
            "QDialogButtonBox QPushButton:hover,QWidget QDialog QPushButton:hover{background:%4;}"
            "QPushButton[default=\"true\"]{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #2563EB,stop:1 #0891B2);color:white;border:0;}"
            "QProgressBar{border:0;background:%4;border-radius:8px;min-height:14px;text-align:center;}"
            "QProgressBar::chunk{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #2563EB,stop:1 #06B6D4);border-radius:8px;}"
            "QCalendarWidget QWidget{background:%3;color:%2;}"
            "QScrollBar:vertical{width:9px;background:%4;margin:4px 0;border-radius:4px;}"
            "QScrollBar::handle:vertical{background:%6;border-radius:4px;min-height:40px;}"
            "QScrollBar::handle:vertical:hover{background:#2563EB;}"
            "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;border:0;background:transparent;}"
            "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:%4;border:0;}"
            "QToolTip{background:%2;color:%3;border:0;border-radius:8px;padding:6px 10px;font-size:12px;}")
                          .arg(background, foreground, surface, scrollbarTrack, border, scrollbarHandle, muted));
        m_greeting->setStyleSheet(QStringLiteral("font-size:24px;font-weight:700;color:%1;background:transparent;").arg(foreground));
        m_name->setStyleSheet(QStringLiteral("font-size:13px;font-weight:600;color:%1;background:transparent;").arg(muted));
        m_status->setStyleSheet(QStringLiteral(
            "QLabel#statusPill{background:%1;color:%2;border:1px solid %3;border-radius:12px;padding:7px 13px;font-size:12px;}")
                                  .arg(surface, muted, border));
        if (m_content) {
            for (QFrame *frame : m_content->findChildren<QFrame *>()) {
                if (frame->objectName() == QStringLiteral("section")) {
                    frame->setStyleSheet(QStringLiteral(
                        "QFrame#section{background:%1;border:1px solid %2;border-radius:20px;}")
                        .arg(surface, border));
                } else if (frame->objectName() == QStringLiteral("card")) {
                    frame->setStyleSheet(QStringLiteral(
                        "QFrame#card{background:%1;border:1px solid %2;border-radius:18px;}")
                        .arg(cardSurface, border));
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
                } else if (target->objectName() == QStringLiteral("calendarChip")) {
                    const QVariant color = target->property("htChipColor");
                    const QColor c = color.isValid() ? QColor(color.toString()) : QColor("#2F7CF6");
                    target->setStyleSheet(QStringLiteral(
                        "QLabel#calendarChip{background:rgba(%1,%2,%3,%4);color:%5;border-radius:10px;padding:4px 10px;font-size:12px;font-weight:700;}")
                                        .arg(c.red()).arg(c.green()).arg(c.blue())
                                        .arg(dark ? 110 : 70)
                                        .arg(dark ? c.lighter(150).name() : c.darker(130).name()));
                } else if (target->objectName() == QStringLiteral("cardHeading")) {
                    target->setStyleSheet(QStringLiteral(
                        "font-size:15px;font-weight:700;color:%1;").arg(foreground));
                }
            }
            for (QPushButton *button : m_content->findChildren<QPushButton *>()) {
                const QVariant accent = button->property("htButtonAccent");
                if (accent.isValid()) {
                    const QColor buttonAccent(accent.toString());
                    button->setStyleSheet(QStringLiteral(
                        "QPushButton{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 %1,stop:1 #0891B2);color:white;border:0;border-radius:13px;padding:10px 16px;font-size:14px;font-weight:700;}"
                        "QPushButton:hover{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 %2,stop:1 %2);}"
                        "QPushButton:pressed{padding-top:12px;padding-bottom:8px;}"
                        "QPushButton:disabled{background:#CBD5E1;color:#64748B;} QPushButton:focus{outline:0;}")
                        .arg(accent.toString(), buttonAccent.darker(115).name()));
                } else if (button->objectName().startsWith(QStringLiteral("todayTask_"))) {
                    const bool done = button->text().startsWith(QStringLiteral("✓"));
                    button->setStyleSheet(QStringLiteral(
                        "QPushButton{text-align:left;padding:10px 15px;border:0;border-radius:14px;background:%1;color:white;font-size:14px;font-weight:700;}"
                        "QPushButton:hover{background:#2563D8;}")
                        .arg(done ? QStringLiteral("#2F7CF6")
                                  : dark ? QStringLiteral("#355469") : QStringLiteral("#69a6ce")));
                } else if (button->objectName().startsWith(QStringLiteral("profileReminder_"))) {
                    const bool enabled = button->text().startsWith(QStringLiteral("ON"));
                    button->setStyleSheet(enabled
                        ? QStringLiteral("QPushButton{background:#2F7CF6;color:white;border:0;border-radius:12px;padding:10px 12px;font-size:14px;font-weight:700;text-align:left;}")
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
                        "QProgressBar{border:0;background:%1;border-radius:9px;min-height:16px;}"
                        "QProgressBar::chunk{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #2563EB,stop:1 #06B6D4);border-radius:9px;}")
                        .arg(dark ? QStringLiteral("#22354F") : QStringLiteral("#E3ECF4")));
                } else if (bar->objectName() == QStringLiteral("todayWaterProgress")) {
                    bar->setStyleSheet(QStringLiteral(
                        "QProgressBar{border:0;background:%1;border-radius:9px;min-height:16px;text-align:center;color:%2;}"
                        "QProgressBar::chunk{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #06B6D4,stop:1 #2563EB);border-radius:9px;}")
                        .arg(dark ? QStringLiteral("#22354F") : QStringLiteral("#E3F2F5"),
                             dark ? QStringLiteral("#F1F5F9") : QStringLiteral("#0F172A")));
                }
            }
            if (auto *calendar = m_content->findChild<QCalendarWidget *>(
                    QStringLiteral("healthCalendar"))) {
                calendar->setStyleSheet(QStringLiteral(
                    "QCalendarWidget QWidget{background:%1;color:%2;}"
                    "QCalendarWidget QToolButton{background:#2F7CF6;color:white;border:0;border-radius:17px;min-width:36px;min-height:36px;font-size:14px;font-weight:700;}"
                    "QCalendarWidget QToolButton:hover{background:#2563D8;}"
                    "QCalendarWidget QSpinBox{background:%1;color:%2;border:1px solid %3;border-radius:8px;padding:3px 6px;min-width:64px;}"
                    "QCalendarWidget QSpinBox::up-button,QCalendarWidget QSpinBox::down-button{width:20px;border:0;background:transparent;}"
                    "QCalendarWidget QAbstractItemView:enabled{background:%1;color:%2;selection-background-color:#2F7CF6;selection-color:white;font-size:13px;outline:0;}"
                    "QCalendarWidget QAbstractItemView:item{padding:10px;border-radius:11px;}"
                    "QCalendarWidget QAbstractItemView:item:enabled:hover{background:rgba(39,127,195,0.07);border-radius:11px;}"
                    "QCalendarWidget QAbstractItemView:item:weekend{color:#c08a6f;}")
                    .arg(surface, foreground, border));
            }
            if (auto *detailCard = m_content->findChild<QFrame *>(
                    QStringLiteral("calendarDetailCard"))) {
                detailCard->setStyleSheet(QStringLiteral(
                    "QFrame#calendarDetailCard{background:%1;border:1px solid %2;border-radius:16px;}")
                    .arg(dark ? QStringLiteral("#111827") : QStringLiteral("#ffffff"),
                         dark ? QStringLiteral("#273449") : QStringLiteral("#E3EDF8")));
            }
            for (QWidget *child : m_content->findChildren<QWidget *>())
                child->update();
        }
        updateNavigationAppearance();
        refreshProfileButton();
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

    void addBloodPressure()
    {
        const QJsonObject bloodPressure = m_dashboard.value("blood_pressure").toObject();
        bool accepted = false;
        const int systolic = QInputDialog::getInt(this, QStringLiteral("Log blood pressure"),
            QStringLiteral("Systolic (mmHg)"), bloodPressure.value("systolic").toInt(120),
            50, 260, 1, &accepted);
        if (!accepted)
            return;
        const int diastolic = QInputDialog::getInt(this, QStringLiteral("Log blood pressure"),
            QStringLiteral("Diastolic (mmHg)"), bloodPressure.value("diastolic").toInt(80),
            40, 180, 1, &accepted);
        if (!accepted)
            return;
        if (systolic <= diastolic) {
            m_status->setText(QStringLiteral("Systolic must be greater than diastolic."));
            return;
        }
        const int pulse = QInputDialog::getInt(this, QStringLiteral("Log blood pressure"),
            QStringLiteral("Pulse (bpm, optional — 0 to skip)"),
            bloodPressure.value("pulse").toInt(), 0, 250, 1, &accepted);
        if (!accepted)
            return;
        if (pulse > 0 && pulse < 20) {
            m_status->setText(QStringLiteral("Pulse must be between 20 and 250 bpm, or 0 to skip."));
            return;
        }
        QJsonObject payload{{QStringLiteral("systolic"), systolic},
                            {QStringLiteral("diastolic"), diastolic}};
        if (pulse > 0)
            payload.insert(QStringLiteral("pulse"), pulse);
        record(QStringLiteral("blood_pressure"), payload);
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

    void addHourlySteps()
    {
        bool accepted = false;
        const int hour = QInputDialog::getInt(this, QStringLiteral("Log hourly steps"),
            QStringLiteral("Hour of day (0-23)"), QTime::currentTime().hour(), 0, 23, 1, &accepted);
        if (!accepted)
            return;
        const int value = QInputDialog::getInt(this, QStringLiteral("Log hourly steps"),
            QStringLiteral("Steps in this hour"), 0, 0, 200000, 50, &accepted);
        if (accepted)
            record(QStringLiteral("steps"), {{QStringLiteral("count"), value},
                                              {QStringLiteral("hour"), hour},
                                              {QStringLiteral("add"), true}});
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

    bool profileComplete() const
    {
        return m_dashboard.value("profile").toObject()
            .value(QStringLiteral("complete")).toBool();
    }

    static QString avatarColorHex(const QString &color)
    {
        if (color == QStringLiteral("green")) return QStringLiteral("#2FA97C");
        if (color == QStringLiteral("purple")) return QStringLiteral("#8B5CF6");
        if (color == QStringLiteral("orange")) return QStringLiteral("#F59E0B");
        if (color == QStringLiteral("pink")) return QStringLiteral("#EC4899");
        return QStringLiteral("#2F7CF6");
    }

    static QString userInitials(const QString &name)
    {
        const QString trimmed = name.trimmed();
        if (trimmed.isEmpty() || trimmed.toUpper() == QStringLiteral("USER"))
            return QStringLiteral("?");
        QString initials;
        for (const QString &part : trimmed.split(QChar(' '), Qt::SkipEmptyParts)) {
            initials += part.left(1).toUpper();
            if (initials.size() >= 2)
                break;
        }
        return initials.isEmpty() ? QStringLiteral("?") : initials;
    }

    QString headerSubtitle() const
    {
        const QJsonObject profile = m_dashboard.value("profile").toObject();
        QStringList parts;
        if (profile.value(QStringLiteral("age")).isDouble())
            parts.append(QStringLiteral("%1 years").arg(profile.value("age").toInt()));
        QStringList hobbies;
        for (const QJsonValue &hobby : profile.value("hobbies").toArray())
            hobbies.append(hobby.toString());
        if (!hobbies.isEmpty())
            parts.append(hobbies.join(QStringLiteral(", ")));
        else if (!profile.value("bio").toString().isEmpty())
            parts.append(profile.value("bio").toString());
        if (parts.isEmpty())
            return QStringLiteral("Set up your profile for tips made for you");
        return parts.join(QStringLiteral(" · "));
    }

    void refreshHeader()
    {
        if (!m_greeting || !m_name)
            return;
        const QJsonObject user = m_dashboard.value("user").toObject();
        const QString displayName = user.value("name").toString();
        const bool hasDisplayName = !displayName.trimmed().isEmpty()
            && displayName.trimmed().toUpper() != QStringLiteral("USER");
        const QString greeting = hasDisplayName
            ? QStringLiteral("%1, %2").arg(user.value("greeting").toString(), displayName)
            : user.value("greeting").toString();
        if (m_greeting->text() != greeting)
            m_greeting->setText(greeting);
        const QString subtitle = headerSubtitle();
        if (m_name->text() != subtitle)
            m_name->setText(subtitle);
        refreshProfileButton();
    }

    void refreshProfileButton()
    {
        if (!m_profileButton)
            return;
        const QJsonObject user = m_dashboard.value("user").toObject();
        const QJsonObject profile = m_dashboard.value("profile").toObject();
        const QString initials = userInitials(user.value("name").toString());
        const QString color = avatarColorHex(profile.value("avatar_color").toString());
        if (m_profileButton->text() != initials)
            m_profileButton->setText(initials);
        const QColor avatarColor(color);
        const QString style = QStringLiteral(
            "QPushButton{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 %1,stop:1 %2);"
            "color:white;border:2px solid white;border-radius:23px;"
            "font-size:15px;font-weight:700;}QPushButton:hover{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 %3,stop:1 %3);}")
            .arg(color, avatarColor.darker(125).name(), avatarColor.darker(112).name());
        if (m_profileButton->styleSheet() != style)
            m_profileButton->setStyleSheet(style);
    }

    // Modal login gate. registerMode=true shows the first-run
    // "create your login" form; otherwise username + password.
    // Returns true only after the backend accepts the credentials
    // (the reply handler accepts m_loginDialog); false = user closed it.
    bool showLoginDialog(bool registerMode, const QString &presetUsername)
    {
        QDialog dialog(this);
        m_loginDialog = &dialog;
        dialog.setObjectName(QStringLiteral("loginDialog"));
        dialog.setWindowTitle(registerMode
            ? QStringLiteral("Welcome to HealthTracker — create your login")
            : QStringLiteral("Log in to HealthTracker"));
        dialog.setWindowIcon(QIcon(logoPixmap(64)));
        dialog.setModal(true);
        dialog.setFixedSize(820, registerMode ? 560 : 520);
        dialog.setStyleSheet(QStringLiteral(
            "QDialog#loginDialog{background:#ffffff;}"
            "QFrame#loginBrand{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,"
            "stop:0 #0EA5B7,stop:0.55 #2563EB,stop:1 #4338CA);}"
            "QDialog#loginDialog QLineEdit{background:#F8FAFC;border:1.5px solid #E2E8F0;"
            "border-radius:12px;padding:10px 14px;font-size:14px;color:#0F172A;"
            "selection-background-color:#2563EB;selection-color:white;}"
            "QDialog#loginDialog QLineEdit:focus{border:1.5px solid #2563EB;background:#ffffff;}"
            "QDialog#loginDialog QLineEdit:disabled{background:#F1F5F9;color:#94A3B8;}"
            "QPushButton#loginExitButton{background:transparent;border:1.5px solid #E2E8F0;"
            "border-radius:12px;padding:10px 20px;color:#64748B;font-size:14px;font-weight:700;}"
            "QPushButton#loginExitButton:hover{background:#F8FAFC;color:#0F172A;}"
            "QPushButton#loginShowPassword{background:#F8FAFC;border:1.5px solid #E2E8F0;"
            "border-radius:12px;}"
            "QPushButton#loginShowPassword:hover{background:#EFF6FF;border-color:#BFDBFE;}"));

        auto *root = new QHBoxLayout(&dialog);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);

        // Brand panel (left): gradient, logo, tagline, feature bullets.
        auto *brand = new QFrame(&dialog);
        brand->setObjectName(QStringLiteral("loginBrand"));
        brand->setMinimumWidth(300);
        auto *brandLayout = new QVBoxLayout(brand);
        brandLayout->setContentsMargins(34, 34, 34, 30);
        brandLayout->setSpacing(12);
        auto *brandLogo = new QLabel(&dialog);
        brandLogo->setPixmap(logoPixmap(56));
        brandLogo->setFixedSize(56, 56);
        brandLayout->addWidget(brandLogo);
        auto *brandName = label(QStringLiteral("HealthTracker"), 25, true, QStringLiteral("#FFFFFF"));
        brandName->setObjectName(QStringLiteral("loginBrandName"));
        brandLayout->addWidget(brandName);
        brandLayout->addWidget(label(
            QStringLiteral("Your health, beautifully in sync."), 14, false, QStringLiteral("#DBEAFE")));
        brandLayout->addSpacing(10);
        const QStringList features = {
            QStringLiteral("Steps, sleep, water and workouts at a glance"),
            QStringLiteral("Trends, calendar and health reports"),
            QStringLiteral("Daily goals, reminders and achievements")};
        for (const QString &feature : features) {
            auto *row = new QHBoxLayout;
            row->setSpacing(10);
            auto *tick = new QLabel(&dialog);
            tick->setPixmap(svgIconPixmap(QStringLiteral("check"), QStringLiteral("#7DD3FC"), 20));
            tick->setFixedSize(20, 20);
            row->addWidget(tick);
            row->addWidget(label(feature, 13, false, QStringLiteral("#EFF6FF")));
            brandLayout->addLayout(row);
        }
        brandLayout->addStretch();
        auto *privacyRow = new QHBoxLayout;
        privacyRow->setSpacing(9);
        auto *shield = new QLabel(&dialog);
        shield->setPixmap(svgIconPixmap(QStringLiteral("shield"), QStringLiteral("#93C5FD"), 20));
        shield->setFixedSize(20, 20);
        privacyRow->addWidget(shield);
        privacyRow->addWidget(label(
            QStringLiteral("Private by design — your data stays on this device."),
            12, false, QStringLiteral("#BFDBFE")));
        brandLayout->addLayout(privacyRow);
        root->addWidget(brand);

        // Form panel (right).
        auto *panel = new QWidget(&dialog);
        auto *layout = new QVBoxLayout(panel);
        layout->setContentsMargins(38, 34, 38, 30);
        layout->setSpacing(10);

        auto *title = label(registerMode ? QStringLiteral("Create your login")
                                         : QStringLiteral("Welcome back"),
                            27, true, ink);
        title->setObjectName(QStringLiteral("loginTitle"));
        layout->addWidget(title);
        layout->addWidget(label(registerMode
            ? QStringLiteral("Choose a username and password for this device. "
                             "You will use them every time you open the app.")
            : QStringLiteral("Log in to open your personal health dashboard."),
            13, false, QStringLiteral("#64748B")));
        layout->addSpacing(8);

        auto *errorLabel = label(QString(), 13, false, QStringLiteral("#B91C1C"));
        errorLabel->setObjectName(QStringLiteral("loginError"));
        errorLabel->setStyleSheet(QStringLiteral(
            "QLabel#loginError{background:#FEF2F2;border:1px solid #FECACA;"
            "border-radius:11px;padding:9px 13px;font-size:13px;font-weight:600;color:#B91C1C;}"));
        errorLabel->setVisible(false);
        m_loginErrorLabel = errorLabel;
        layout->addWidget(errorLabel);

        layout->addWidget(label(QStringLiteral("USERNAME"), 11, true, QStringLiteral("#64748B")));
        auto *usernameEdit = new QLineEdit(presetUsername, &dialog);
        usernameEdit->setObjectName(QStringLiteral("loginUsername"));
        usernameEdit->setPlaceholderText(QStringLiteral("Enter your username"));
        usernameEdit->setMinimumHeight(46);
        layout->addWidget(usernameEdit);

        layout->addWidget(label(QStringLiteral("PASSWORD"), 11, true, QStringLiteral("#64748B")));
        auto *passwordRow = new QHBoxLayout;
        passwordRow->setSpacing(8);
        auto *passwordEdit = new QLineEdit(&dialog);
        passwordEdit->setObjectName(QStringLiteral("loginPassword"));
        passwordEdit->setPlaceholderText(QStringLiteral("Enter your password"));
        passwordEdit->setEchoMode(QLineEdit::Password);
        passwordEdit->setMinimumHeight(46);
        m_loginPasswordEdit = passwordEdit;
        passwordRow->addWidget(passwordEdit, 1);
        auto *showPassword = new QPushButton(&dialog);
        showPassword->setObjectName(QStringLiteral("loginShowPassword"));
        showPassword->setCheckable(true);
        showPassword->setCursor(Qt::PointingHandCursor);
        showPassword->setFixedSize(46, 46);
        showPassword->setToolTip(QStringLiteral("Show or hide password"));
        showPassword->setIcon(svgIcon(QStringLiteral("eye"), QStringLiteral("#64748B"), 20));
        showPassword->setIconSize(QSize(20, 20));
        passwordRow->addWidget(showPassword);
        layout->addLayout(passwordRow);

        QLineEdit *confirmEdit = nullptr;
        if (registerMode) {
            layout->addWidget(label(QStringLiteral("CONFIRM PASSWORD"), 11, true,
                                    QStringLiteral("#64748B")));
            confirmEdit = new QLineEdit(&dialog);
            confirmEdit->setObjectName(QStringLiteral("loginConfirmPassword"));
            confirmEdit->setPlaceholderText(QStringLiteral("Repeat your password"));
            confirmEdit->setEchoMode(QLineEdit::Password);
            confirmEdit->setMinimumHeight(46);
            layout->addWidget(confirmEdit);
        }
        connect(showPassword, &QPushButton::toggled, &dialog,
                [passwordEdit, confirmEdit, showPassword](bool shown) {
                    const auto mode = shown ? QLineEdit::Normal : QLineEdit::Password;
                    passwordEdit->setEchoMode(mode);
                    if (confirmEdit)
                        confirmEdit->setEchoMode(mode);
                    showPassword->setIcon(svgIcon(shown ? QStringLiteral("eye-off")
                                                        : QStringLiteral("eye"),
                                                  QStringLiteral("#64748B"), 20));
                });

        layout->addWidget(label(
            registerMode
                ? QStringLiteral("Use at least 6 characters. There is no password recovery, "
                                 "so keep it somewhere safe.")
                : QStringLiteral("Your data is protected by this local password and "
                                 "never leaves this device."),
            12, false, QStringLiteral("#94A3B8")));
        layout->addStretch();

        auto *buttons = new QHBoxLayout;
        buttons->setSpacing(12);
        auto *exitButton = new QPushButton(QStringLiteral("Exit"), &dialog);
        exitButton->setObjectName(QStringLiteral("loginExitButton"));
        exitButton->setCursor(Qt::PointingHandCursor);
        exitButton->setMinimumHeight(48);
        connect(exitButton, &QPushButton::clicked, &dialog, &QDialog::reject);
        auto *primary = new QPushButton(registerMode
            ? QStringLiteral("Create account & log in")
            : QStringLiteral("Log in"), &dialog);
        primary->setObjectName(QStringLiteral("loginButton"));
        primary->setCursor(Qt::PointingHandCursor);
        primary->setDefault(true);
        primary->setMinimumHeight(48);
        primary->setStyleSheet(QStringLiteral(
            "QPushButton{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
            "stop:0 #2563EB,stop:1 #0891B2);color:white;border:0;border-radius:12px;"
            "font-size:15px;font-weight:700;padding:10px 22px;}"
            "QPushButton:hover{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
            "stop:0 #1D4ED8,stop:1 #0E7490);}"
            "QPushButton:pressed{padding-top:12px;padding-bottom:8px;}"
            "QPushButton:focus{outline:0;}"
            "QPushButton:disabled{background:#93C5FD;}"));
        m_loginPrimaryButton = primary;
        m_loginPrimaryText = primary->text();
        buttons->addWidget(exitButton);
        buttons->addWidget(primary, 1);
        layout->addLayout(buttons);

        auto *footerRow = new QHBoxLayout;
        footerRow->setSpacing(8);
        auto *lockIcon = new QLabel(&dialog);
        lockIcon->setPixmap(svgIconPixmap(QStringLiteral("lock"), QStringLiteral("#94A3B8"), 16));
        lockIcon->setFixedSize(16, 16);
        footerRow->addWidget(lockIcon);
        footerRow->addWidget(label(
            QStringLiteral("Local login only — no account, no cloud, no tracking."),
            12, false, QStringLiteral("#94A3B8")));
        layout->addSpacing(2);
        layout->addLayout(footerRow);
        root->addWidget(panel, 1);

        m_loginInputs = {usernameEdit, passwordEdit, showPassword, exitButton};
        if (confirmEdit)
            m_loginInputs.append(confirmEdit);

        const auto submit = [this, &dialog, registerMode, usernameEdit, passwordEdit,
                             confirmEdit, errorLabel, primary] {
            const QString username = usernameEdit->text().trimmed();
            const QString password = passwordEdit->text();
            QString problem;
            if (username.size() < 3)
                problem = QStringLiteral("Username must be at least 3 characters.");
            else if (password.size() < 6)
                problem = QStringLiteral("Password must be at least 6 characters.");
            else if (registerMode && confirmEdit && password != confirmEdit->text())
                problem = QStringLiteral("Passwords do not match.");
            if (!problem.isEmpty()) {
                errorLabel->setText(problem);
                errorLabel->setVisible(true);
                return;
            }
            errorLabel->clear();
            errorLabel->setVisible(false);
            for (QWidget *input : m_loginInputs)
                input->setEnabled(false);
            primary->setEnabled(false);
            primary->setText(registerMode ? QStringLiteral("Creating…")
                                          : QStringLiteral("Logging in…"));
            QJsonObject payload;
            payload.insert(QStringLiteral("username"), username);
            payload.insert(QStringLiteral("password"), password);
            QNetworkRequest request(QUrl(QStringLiteral("http://127.0.0.1:%1%2")
                .arg(m_port)
                .arg(registerMode ? QStringLiteral("/api/auth/register")
                                  : QStringLiteral("/api/auth/login"))));
            request.setHeader(QNetworkRequest::ContentTypeHeader,
                              QStringLiteral("application/json"));
            m_network->post(request,
                            QJsonDocument(payload).toJson(QJsonDocument::Compact));
        };
        connect(primary, &QPushButton::clicked, &dialog, submit);
        connect(usernameEdit, &QLineEdit::returnPressed, &dialog, submit);
        connect(passwordEdit, &QLineEdit::returnPressed, &dialog, submit);
        if (confirmEdit)
            connect(confirmEdit, &QLineEdit::returnPressed, &dialog, submit);

        (usernameEdit->text().isEmpty() ? usernameEdit : passwordEdit)->setFocus();
        const bool accepted = dialog.exec() == QDialog::Accepted;
        m_loginDialog = nullptr;
        m_loginErrorLabel = nullptr;
        m_loginPrimaryButton = nullptr;
        m_loginPasswordEdit = nullptr;
        m_loginInputs.clear();
        return accepted;
    }

    void showProfileDialog(bool firstRun)
    {
        const QJsonObject profile = m_dashboard.value("profile").toObject();
        const QJsonObject user = m_dashboard.value("user").toObject();
        const QString currentName = user.value("name").toString();
        const bool hasName = !currentName.trimmed().isEmpty()
            && currentName.trimmed().toUpper() != QStringLiteral("USER");

        QDialog dialog(this);
        dialog.setWindowTitle(firstRun ? QStringLiteral("Welcome — set up your profile")
                                       : QStringLiteral("Edit profile"));
        dialog.setMinimumWidth(430);
        auto *layout = new QVBoxLayout(&dialog);
        if (firstRun) {
            auto *intro = label(QStringLiteral(
                "Tell us a little about yourself. Your age, height, weight, and hobbies "
                "let the app tailor step, workout, heart-rate, and blood-pressure tips to you."),
                13, false, "#53637a");
            layout->addWidget(intro);
        }

        auto *previewRow = new QHBoxLayout;
        auto *preview = new QLabel(&dialog);
        preview->setFixedSize(56, 56);
        preview->setAlignment(Qt::AlignCenter);
        previewRow->addWidget(preview);
        auto *form = new QFormLayout;
        auto *nameEdit = new QLineEdit(hasName ? currentName : QString(), &dialog);
        nameEdit->setPlaceholderText(QStringLiteral("Your name"));
        form->addRow(QStringLiteral("Name"), nameEdit);
        auto *ageSpin = new QSpinBox(&dialog);
        ageSpin->setRange(5, 120);
        ageSpin->setSuffix(QStringLiteral(" years"));
        ageSpin->setValue(profile.value("age").isDouble()
                              ? profile.value("age").toInt() : 25);
        form->addRow(QStringLiteral("Age"), ageSpin);
        auto *heightSpin = new QDoubleSpinBox(&dialog);
        heightSpin->setRange(80, 250);
        heightSpin->setDecimals(0);
        heightSpin->setSuffix(QStringLiteral(" cm"));
        heightSpin->setValue(profile.value("height_cm").toDouble(170));
        form->addRow(QStringLiteral("Height"), heightSpin);
        auto *weightSpin = new QDoubleSpinBox(&dialog);
        weightSpin->setRange(20, 500);
        weightSpin->setDecimals(1);
        weightSpin->setSuffix(QStringLiteral(" kg"));
        weightSpin->setValue(profile.value("weight_kg").toDouble(70));
        form->addRow(QStringLiteral("Weight"), weightSpin);
        auto *colorCombo = new QComboBox(&dialog);
        const QStringList colorNames = {QStringLiteral("Blue"), QStringLiteral("Green"),
                                        QStringLiteral("Purple"), QStringLiteral("Orange"),
                                        QStringLiteral("Pink")};
        colorCombo->addItems(colorNames);
        const int colorIndex = qMax(0, colorNames.indexOf(
            profile.value("avatar_color").toString().isEmpty()
                ? QStringLiteral("blue")
                : profile.value("avatar_color").toString().at(0).toUpper()
                      + profile.value("avatar_color").toString().mid(1)));
        colorCombo->setCurrentIndex(colorIndex);
        form->addRow(QStringLiteral("Profile color"), colorCombo);
        previewRow->addLayout(form, 1);
        layout->addLayout(previewRow);

        auto *bioEdit = new QLineEdit(profile.value("bio").toString(), &dialog);
        bioEdit->setPlaceholderText(QStringLiteral("e.g. Student, morning walker (optional)"));
        auto *form2 = new QFormLayout;
        form2->addRow(QStringLiteral("Profile line"), bioEdit);
        QStringList hobbyNames;
        for (const QJsonValue &hobby : profile.value("hobbies").toArray())
            hobbyNames.append(hobby.toString());
        auto *hobbiesEdit = new QLineEdit(hobbyNames.join(QStringLiteral(", ")), &dialog);
        hobbiesEdit->setPlaceholderText(QStringLiteral("Walking, cycling, yoga"));
        form2->addRow(QStringLiteral("Hobbies"), hobbiesEdit);
        auto *bloodEdit = new QLineEdit(profile.value("blood_type").toString(), &dialog);
        form2->addRow(QStringLiteral("Blood type"), bloodEdit);
        auto *allergiesEdit = new QLineEdit(profile.value("allergies").toString(), &dialog);
        form2->addRow(QStringLiteral("Allergies"), allergiesEdit);
        auto *emergencyEdit = new QLineEdit(
            profile.value("emergency_contact").toString(), &dialog);
        form2->addRow(QStringLiteral("Emergency contact"), emergencyEdit);
        auto *conditionsEdit = new QLineEdit(
            profile.value("medical_conditions").toString(), &dialog);
        form2->addRow(QStringLiteral("Medical conditions"), conditionsEdit);
        layout->addLayout(form2);
        layout->addWidget(label(QStringLiteral(
            "Emergency details are optional and stored only on this device."),
            11, false, "#78839a"));

        // Login-account editing (skipped on first run: the login dialog
        // has just created the account before the dashboard opens).
        QLineEdit *accountUsernameEdit = nullptr;
        QLineEdit *currentPasswordEdit = nullptr;
        QLineEdit *newPasswordEdit = nullptr;
        QLineEdit *confirmPasswordEdit = nullptr;
        const QString accountUsername =
            m_dashboard.value("account").toObject().value("username").toString().isEmpty()
                ? m_loginUsername
                : m_dashboard.value("account").toObject().value("username").toString();
        if (!firstRun && !accountUsername.isEmpty()) {
            layout->addWidget(label(QStringLiteral("Login details"),
                                    15, true, ink));
            auto *accountForm = new QFormLayout;
            accountUsernameEdit = new QLineEdit(accountUsername, &dialog);
            accountUsernameEdit->setObjectName(QStringLiteral("accountUsername"));
            accountForm->addRow(QStringLiteral("Username"), accountUsernameEdit);
            currentPasswordEdit = new QLineEdit(&dialog);
            currentPasswordEdit->setObjectName(QStringLiteral("accountCurrentPassword"));
            currentPasswordEdit->setEchoMode(QLineEdit::Password);
            currentPasswordEdit->setPlaceholderText(
                QStringLiteral("Required only if changing login details"));
            accountForm->addRow(QStringLiteral("Current password"), currentPasswordEdit);
            newPasswordEdit = new QLineEdit(&dialog);
            newPasswordEdit->setObjectName(QStringLiteral("accountNewPassword"));
            newPasswordEdit->setEchoMode(QLineEdit::Password);
            newPasswordEdit->setPlaceholderText(
                QStringLiteral("Leave blank to keep your password"));
            accountForm->addRow(QStringLiteral("New password"), newPasswordEdit);
            confirmPasswordEdit = new QLineEdit(&dialog);
            confirmPasswordEdit->setObjectName(QStringLiteral("accountConfirmPassword"));
            confirmPasswordEdit->setEchoMode(QLineEdit::Password);
            accountForm->addRow(QStringLiteral("Confirm new password"),
                                confirmPasswordEdit);
            layout->addLayout(accountForm);
        }

        const auto updatePreview = [preview, nameEdit, colorCombo] {
            preview->setText(userInitials(nameEdit->text()));
            const QString color = avatarColorHex(
                colorCombo->currentText().toLower());
            preview->setStyleSheet(QStringLiteral(
                "background:%1;color:white;border-radius:28px;font-size:20px;font-weight:700;")
                .arg(color));
        };
        connect(nameEdit, &QLineEdit::textChanged, this, updatePreview);
        connect(colorCombo, &QComboBox::currentTextChanged, this, updatePreview);
        updatePreview();

        auto *buttons = new QDialogButtonBox(&dialog);
        auto *save = buttons->addButton(firstRun ? QStringLiteral("Save profile")
                                                 : QStringLiteral("Save"),
                                        QDialogButtonBox::AcceptRole);
        buttons->addButton(QDialogButtonBox::Cancel);
        if (firstRun)
            buttons->addButton(QStringLiteral("Skip for now"), QDialogButtonBox::RejectRole);
        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, [this, &dialog, nameEdit,
                ageSpin, heightSpin, weightSpin, colorCombo, bioEdit, hobbiesEdit,
                bloodEdit, allergiesEdit, emergencyEdit, conditionsEdit,
                accountUsernameEdit, currentPasswordEdit, newPasswordEdit,
                confirmPasswordEdit, accountUsername] {
            const QString name = nameEdit->text().trimmed();
            if (name.isEmpty()) {
                QMessageBox::warning(&dialog, QStringLiteral("Profile"),
                    QStringLiteral("Please enter your name so the app can greet you properly."));
                return;
            }
            QStringList hobbies;
            const QStringList raw = hobbiesEdit->text().split(QChar(','));
            for (const QString &part : raw) {
                const QString hobby = part.trimmed();
                if (!hobby.isEmpty() && !hobbies.contains(hobby, Qt::CaseInsensitive))
                    hobbies.append(hobby);
            }
            QJsonArray hobbyArray;
            for (const QString &hobby : hobbies)
                hobbyArray.append(hobby);
            QJsonObject payload;
            payload.insert(QStringLiteral("name"), name);
            payload.insert(QStringLiteral("age"), ageSpin->value());
            payload.insert(QStringLiteral("height_cm"), heightSpin->value());
            payload.insert(QStringLiteral("weight_kg"), weightSpin->value());
            payload.insert(QStringLiteral("avatar_color"),
                           colorCombo->currentText().toLower());
            payload.insert(QStringLiteral("bio"), bioEdit->text().trimmed());
            payload.insert(QStringLiteral("hobbies"), hobbyArray);
            payload.insert(QStringLiteral("blood_type"), bloodEdit->text().trimmed());
            payload.insert(QStringLiteral("allergies"), allergiesEdit->text().trimmed());
            payload.insert(QStringLiteral("emergency_contact"),
                           emergencyEdit->text().trimmed());
            payload.insert(QStringLiteral("medical_conditions"),
                           conditionsEdit->text().trimmed());
            QJsonObject accountPayload;
            if (accountUsernameEdit) {
                const QString newUsername = accountUsernameEdit->text().trimmed();
                const bool passwordChange = !newPasswordEdit->text().isEmpty();
                if (newUsername != accountUsername || passwordChange) {
                    if (newUsername.size() < 3) {
                        QMessageBox::warning(&dialog, QStringLiteral("Login details"),
                            QStringLiteral("Username must be at least 3 characters."));
                        return;
                    }
                    if (currentPasswordEdit->text().isEmpty()) {
                        QMessageBox::warning(&dialog, QStringLiteral("Login details"),
                            QStringLiteral("Enter your current password to change your "
                                           "login details."));
                        return;
                    }
                    if (passwordChange && newPasswordEdit->text().size() < 6) {
                        QMessageBox::warning(&dialog, QStringLiteral("Login details"),
                            QStringLiteral("New password must be at least 6 characters."));
                        return;
                    }
                    if (passwordChange
                        && newPasswordEdit->text() != confirmPasswordEdit->text()) {
                        QMessageBox::warning(&dialog, QStringLiteral("Login details"),
                            QStringLiteral("New passwords do not match."));
                        return;
                    }
                    accountPayload.insert(QStringLiteral("current_password"),
                                          currentPasswordEdit->text());
                    accountPayload.insert(QStringLiteral("username"), newUsername);
                    if (passwordChange)
                        accountPayload.insert(QStringLiteral("new_password"),
                                              newPasswordEdit->text());
                }
            }
            dialog.accept();
            post(QStringLiteral("/api/profile"), payload);
            if (!accountPayload.isEmpty())
                post(QStringLiteral("/api/auth/update"), accountPayload);
        });
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        dialog.exec();
    }

    void editProfile()
    {
        showProfileDialog(false);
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
            QStringLiteral("weight_records"), QStringLiteral("blood_pressure_records"),
            QStringLiteral("meal_records"),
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
                else if (key == "blood_pressure_records")
                    summaries.append(QStringLiteral("🩸 Blood pressure · %1/%2 mmHg · %3")
                        .arg(item.value("systolic").toInt()).arg(item.value("diastolic").toInt())
                        .arg(item.value("category").toString()));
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
        addGoalButton(QStringLiteral("Log hourly steps"), [this] { addHourlySteps(); });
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
                    auto *button = actionButton(names.at(i), QStringLiteral("#2F7CF6"));
                    connect(button, &QPushButton::clicked, this, [action = actions.at(i)] { action(); });
                    button->setMinimumHeight(44);
                    grid->addWidget(button, i / 2, i % 2);
                }
                layoutOf(track)->addLayout(grid);
                return;
            }
            auto *row = new QHBoxLayout;
            for (int i = 0; i < names.size(); ++i) {
                auto *button = actionButton(names.at(i), QStringLiteral("#2F7CF6"));
                connect(button, &QPushButton::clicked, this, [action = actions.at(i)] { action(); });
                row->addWidget(button, 1);
            }
            layoutOf(track)->addLayout(row);
        };
        buttons({QStringLiteral("🏃 Exercise"), QStringLiteral("😴 Sleep"), QStringLiteral("⚖ Weight")},
                {[this] { addExercise(); }, [this] { addSleep(); }, [this] { addWeight(); }});
        buttons({QStringLiteral("🥗 Meal"), QStringLiteral("🙂 Mood"), QStringLiteral("💊 Medication")},
                {[this] { addMeal(); }, [this] { addMood(); }, [this] { addMedication(); }});
        buttons({QStringLiteral("📓 Journal"), QStringLiteral("🩺 Appointment"),
                 QStringLiteral("🩸 Blood pressure")},
                {[this] { addJournal(); }, [this] { addAppointment(); },
                 [this] { addBloodPressure(); }});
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

    void refreshCalendarDay(const QDate &selected)
    {
        const QJsonObject days = m_dashboard.value("calendar_days").toObject();
        const QString date = selected.toString(Qt::ISODate);
        const QJsonArray events = days.value(date).toArray();
        if (auto *target = m_content->findChild<QLabel *>(QStringLiteral("calendarDateLabel")))
            target->setText(events.isEmpty()
                ? QStringLiteral("%1 · No health entries").arg(date)
                : QStringLiteral("%1 · %2 tracked item(s)").arg(date).arg(events.size()));
        if (auto *row = m_content->findChild<QFrame *>(QStringLiteral("calendarChipRow"))) {
            while (QLayoutItem *item = row->layout()->takeAt(0)) {
                if (QWidget *widget = item->widget())
                    delete widget;
                delete item;
            }
            const QHash<QString, QColor> kindColors = {
                {QStringLiteral("exercise"), QColor("#2563EB")},
                {QStringLiteral("weight"), QColor("#dc554d")},
                {QStringLiteral("sleep"), QColor("#62bfd5")},
                {QStringLiteral("meal"), QColor("#ef8b52")},
                {QStringLiteral("mood"), QColor("#a26fe0")},
                {QStringLiteral("medication"), QColor("#2F7CF6")},
                {QStringLiteral("journal"), QColor("#69c99b")},
                {QStringLiteral("appointment"), QColor("#d59621")},
                {QStringLiteral("blood_pressure"), QColor("#dc554d")},
                {QStringLiteral("goal"), QColor("#22a66f")},
                {QStringLiteral("healthy-day"), QColor("#b5d9c9")}};
            const QHash<QString, QString> kindEmoji = {
                {QStringLiteral("exercise"), QStringLiteral("🏃 Exercise")},
                {QStringLiteral("weight"), QStringLiteral("⚖ Weight")},
                {QStringLiteral("sleep"), QStringLiteral("😴 Sleep")},
                {QStringLiteral("meal"), QStringLiteral("🥗 Meal")},
                {QStringLiteral("mood"), QStringLiteral("🙂 Mood")},
                {QStringLiteral("medication"), QStringLiteral("💊 Medication")},
                {QStringLiteral("journal"), QStringLiteral("📓 Journal")},
                {QStringLiteral("appointment"), QStringLiteral("🩺 Appointment")},
                {QStringLiteral("blood_pressure"), QStringLiteral("🩸 Blood pressure")},
                {QStringLiteral("goal"), QStringLiteral("✅ Goal met")},
                {QStringLiteral("healthy-day"), QStringLiteral("✨ Healthy day")}};
            QStringList kinds;
            for (const QJsonValue &event : events) {
                const QString kind = event.toString();
                if (!kinds.contains(kind))
                    kinds.append(kind);
            }
            QHBoxLayout *chipLayout = qobject_cast<QHBoxLayout *>(row->layout());
            for (const QString &kind : kinds) {
                const QColor color = kindColors.value(kind, QColor("#2F7CF6"));
                auto *chip = new QLabel(kindEmoji.value(kind, kind));
                chip->setObjectName(QStringLiteral("calendarChip"));
                chip->setProperty("htChipColor", color.name());
                chip->setStyleSheet(QStringLiteral(
                    "QLabel#calendarChip{background:rgba(%1,%2,%3,%4);color:%5;border-radius:10px;padding:4px 10px;font-size:12px;font-weight:700;}")
                                    .arg(color.red()).arg(color.green()).arg(color.blue())
                                    .arg(darkPalette ? 110 : 70)
                                    .arg(darkPalette ? color.lighter(150).name() : color.darker(130).name()));
                chipLayout->addWidget(chip);
            }
            chipLayout->addStretch();
        }
        if (auto *summary = m_content->findChild<QLabel *>(QStringLiteral("calendarAppointmentsSummary")))
            summary->setText(appointmentsSummary());
    }

    void renderCalendar()
    {
        auto *calendarSection = section(QStringLiteral("Your health calendar"), QStringLiteral("#f1edff"));
        auto *calendar = new QCalendarWidget;
        calendar->setObjectName(QStringLiteral("healthCalendar"));
        calendar->setGridVisible(true);
        calendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
        calendar->setSelectedDate(QDate::currentDate());
        const QString calendarSurface = darkPalette ? QStringLiteral("#111827") : QStringLiteral("#ffffff");
        const QString calendarText = darkPalette ? QStringLiteral("#eaf2f8") : QStringLiteral("#1E293B");
        calendar->setStyleSheet(QStringLiteral(
            "QCalendarWidget QWidget{background:%1;color:%2;}"
            "QCalendarWidget QToolButton{background:#2F7CF6;color:white;border:0;border-radius:17px;min-width:36px;min-height:36px;font-size:14px;font-weight:700;}"
            "QCalendarWidget QToolButton:hover{background:#2563D8;}"
            "QCalendarWidget QSpinBox{background:%1;color:%2;border:1px solid %3;border-radius:8px;padding:3px 6px;min-width:64px;}"
            "QCalendarWidget QSpinBox::up-button,QCalendarWidget QSpinBox::down-button{width:20px;border:0;background:transparent;}"
            "QCalendarWidget QAbstractItemView:enabled{background:%1;color:%2;selection-background-color:#2F7CF6;selection-color:white;font-size:13px;outline:0;}"
            "QCalendarWidget QAbstractItemView:item{padding:10px;border-radius:11px;}"
            "QCalendarWidget QAbstractItemView:item:enabled:hover{background:rgba(39,127,195,0.07);border-radius:11px;}"
            "QCalendarWidget QAbstractItemView:item:weekend{color:#c08a6f;}")
                                    .arg(calendarSurface, calendarText,
                                         darkPalette ? QStringLiteral("#273449") : QStringLiteral("#d7e2ea")));
        const QJsonObject days = m_dashboard.value("calendar_days").toObject();
        const QHash<QString, QColor> kindColors = {
            {QStringLiteral("exercise"), QColor("#2563EB")},
            {QStringLiteral("weight"), QColor("#dc554d")},
            {QStringLiteral("sleep"), QColor("#62bfd5")},
            {QStringLiteral("meal"), QColor("#ef8b52")},
            {QStringLiteral("mood"), QColor("#a26fe0")},
            {QStringLiteral("medication"), QColor("#2F7CF6")},
            {QStringLiteral("journal"), QColor("#69c99b")},
            {QStringLiteral("appointment"), QColor("#d59621")},
            {QStringLiteral("blood_pressure"), QColor("#dc554d")},
            {QStringLiteral("goal"), QColor("#22a66f")},
            {QStringLiteral("healthy-day"), QColor("#b5d9c9")}};
        for (auto it = days.begin(); it != days.end(); ++it) {
            const QDate date = QDate::fromString(it.key(), Qt::ISODate);
            if (!date.isValid()) continue;
            const QJsonArray events = it.value().toArray();
            if (events.isEmpty()) continue;
            QString kind = events.at(0).toString();
            if (events.size() > 1) kind = QStringLiteral("multiple");
            const QColor color = kind == QStringLiteral("multiple")
                ? QColor("#7b8490") : kindColors.value(kind, QColor("#2F7CF6"));
            QTextCharFormat format;
            format.setBackground(QColor(color.red(), color.green(), color.blue(), 70));
            format.setForeground(darkPalette ? color.lighter(150) : color.darker(130));
            format.setFontWeight(QFont::Bold);
            calendar->setDateTextFormat(date, format);
        }
        QTextCharFormat todayFormat;
        todayFormat.setFontWeight(QFont::Bold);
        todayFormat.setForeground(QColor("#2F7CF6"));
        todayFormat.setFontUnderline(true);
        todayFormat.setUnderlineColor(QColor("#2F7CF6"));
        calendar->setDateTextFormat(QDate::currentDate(), todayFormat);
        layoutOf(calendarSection)->addWidget(calendar);

        auto *detailCard = new QFrame;
        detailCard->setObjectName(QStringLiteral("calendarDetailCard"));
        detailCard->setStyleSheet(QStringLiteral(
            "QFrame#calendarDetailCard{background:%1;border:1px solid %2;border-radius:16px;}")
                                  .arg(calendarSurface, darkPalette ? QStringLiteral("#273449") : QStringLiteral("#E3EDF8")));
        auto *detailLayout = new QVBoxLayout(detailCard);
        detailLayout->setContentsMargins(18, 16, 18, 16);
        detailLayout->setSpacing(10);
        auto *dateLabel = label(QString(), 18, true, ink);
        dateLabel->setObjectName(QStringLiteral("calendarDateLabel"));
        detailLayout->addWidget(dateLabel);
        auto *chipRow = new QFrame;
        chipRow->setObjectName(QStringLiteral("calendarChipRow"));
        chipRow->setStyleSheet(QStringLiteral("QFrame#calendarChipRow{background:transparent;}"));
        auto *chips = new QHBoxLayout(chipRow);
        chips->setContentsMargins(0, 0, 0, 0);
        chips->setSpacing(8);
        detailLayout->addWidget(chipRow);
        auto *appointmentsHeading = label(
            QStringLiteral("Upcoming appointments"), 16, true, ink);
        detailLayout->addWidget(appointmentsHeading);
        auto *appointmentSummary = label(appointmentsSummary(), 14, false, ink);
        appointmentSummary->setObjectName(QStringLiteral("calendarAppointmentsSummary"));
        detailLayout->addWidget(appointmentSummary);
        auto *manage = actionButton(QStringLiteral("Manage appointments"));
        connect(manage, &QPushButton::clicked, this, [this] { manageAppointments(); });
        detailLayout->addWidget(manage);
        detailLayout->addWidget(label(
            QStringLiteral("Activity is colored by kind. Select a date to review what you logged that day."),
            12, false, "#68788e"));
        layoutOf(calendarSection)->addWidget(detailCard);

        connect(calendar, &QCalendarWidget::clicked, this, [this](const QDate &selected) {
            refreshCalendarDay(selected);
        });
        refreshCalendarDay(QDate::currentDate());
        addSection(calendarSection, m_gridColumnCount);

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
        addSection(reports, m_gridColumnCount);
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
        auto *profileSummary = label(headerSubtitle(), 14, false, "#53637a");
        profileSummary->setObjectName(QStringLiteral("profileSummary"));
        layoutOf(profileSection)->addWidget(profileSummary);
        {
            QStringList hobbyNames;
            for (const QJsonValue &hobby : profile.value("hobbies").toArray())
                hobbyNames.append(hobby.toString());
            const QString hobbyText = hobbyNames.isEmpty()
                ? QStringLiteral("No hobbies added yet — tap Edit profile to add some.")
                : QStringLiteral("Hobbies: %1").arg(hobbyNames.join(QStringLiteral(", ")));
            auto *profileHobbies = label(hobbyText, 14, false, ink);
            profileHobbies->setObjectName(QStringLiteral("profileHobbies"));
            layoutOf(profileSection)->addWidget(profileHobbies);
        }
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
        refreshHeader();
        const QJsonObject sleep = m_dashboard.value("sleep").toObject();
        const QJsonObject heart = m_dashboard.value("heart_rate").toObject();
        const QJsonObject bloodPressure = m_dashboard.value("blood_pressure").toObject();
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
        setPageLabelText(QStringLiteral("todayBloodPressureValue"),
            bloodPressureSummaryText(bloodPressure));
        if (QLabel *bloodPressureLabel = m_content->findChild<QLabel *>(
                QStringLiteral("todayBloodPressureValue"))) {
            const QColor categoryColor = bloodPressureCategoryColor(
                bloodPressure.value(QStringLiteral("category")).toString());
            bloodPressureLabel->setProperty("htBaseColor", categoryColor.name());
            const QString style = QStringLiteral(
                "font-size:15px;font-weight:700;color:%1;background:transparent;")
                .arg(categoryColor.name());
            if (bloodPressureLabel->styleSheet() != style)
                bloodPressureLabel->setStyleSheet(style);
        }
        setPageLabelText(QStringLiteral("todayCaloriesBurned"),
            QStringLiteral("%1 kcal burned").arg(calories.value("burned").toInt()));
        setPageLabelText(QStringLiteral("todayStepsSummary"),
            m_stepsDailyView
                ? QStringLiteral("Today  %1 steps   ·   Goal  %2   ·   3-hour goal  %3")
                      .arg(steps.value("today").toInt()).arg(stepsGoal)
                      .arg(qMax(1, (stepsGoal + 7) / 8))
                : QStringLiteral("Today  %1 steps   ·   Goal  %2   ·   Week avg  %3")
                      .arg(steps.value("today").toInt()).arg(stepsGoal)
                      .arg(steps.value("week_average").toInt()));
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

        if (auto *chart = findPageWidget<StepsChart>(QStringLiteral("todayStepsChart"))) {
            // Daily view: today's steps in 3-hour blocks against a prorated
            // per-block goal. Weekly view: one bar per day against the daily goal.
            chart->setValues(
                m_stepsDailyView ? steps.value("day_blocks").toArray()
                                 : steps.value("week").toArray(),
                m_stepsDailyView ? qMax(1, (stepsGoal + 7) / 8) : stepsGoal);
        }
        const auto styleStepsToggle = [this](const QString &name, bool selected) {
            auto *button = m_content->findChild<QPushButton *>(name);
            if (!button)
                return;
            button->setStyleSheet(QStringLiteral(
                "QPushButton{border:0;border-radius:10px;padding:6px 12px;font-size:12px;font-weight:700;background:%1;color:%2;}"
                "QPushButton:hover{background:%3;}")
                .arg(selected ? QStringLiteral("#2F7CF6")
                              : darkPalette ? QStringLiteral("#253b4c") : QStringLiteral("#eaf1f5"),
                     selected ? QStringLiteral("white")
                              : darkPalette ? QStringLiteral("#c1cfdb") : QStringLiteral("#536b7d"),
                     selected ? QStringLiteral("#2563D8") : QStringLiteral("#dbeafe")));
        };
        styleStepsToggle(QStringLiteral("todayStepsDailyButton"), m_stepsDailyView);
        styleStepsToggle(QStringLiteral("todayStepsWeeklyButton"), !m_stepsDailyView);

        const QJsonArray recItems = m_dashboard.value("personal_recommendations").toArray();
        for (int index = 0; index < 6; ++index) {
            auto *dot = m_content->findChild<QLabel *>(
                QStringLiteral("todayRecDot_%1").arg(index));
            auto *title = m_content->findChild<QLabel *>(
                QStringLiteral("todayRecTitle_%1").arg(index));
            auto *detail = m_content->findChild<QLabel *>(
                QStringLiteral("todayRecDetail_%1").arg(index));
            if (!dot || !title || !detail)
                continue;
            const bool hasRec = index < recItems.size();
            dot->setVisible(hasRec);
            title->setVisible(hasRec);
            detail->setVisible(hasRec);
            if (!hasRec)
                continue;
            const QJsonObject rec = recItems.at(index).toObject();
            if (title->text() != rec.value("title").toString())
                title->setText(rec.value("title").toString());
            if (detail->text() != rec.value("detail").toString())
                detail->setText(rec.value("detail").toString());
            const QString level = rec.value("level").toString();
            const QString dotStyle = QStringLiteral(
                "font-size:13px;font-weight:700;color:%1;background:transparent;")
                .arg(level == QStringLiteral("good") ? QStringLiteral("#18815d")
                     : level == QStringLiteral("attention") ? QStringLiteral("#dc554d")
                                                            : QStringLiteral("#d59621"));
            if (dot->styleSheet() != dotStyle)
                dot->setStyleSheet(dotStyle);
        }
        if (auto *chart = findPageWidget<BloodPressureChart>(
                QStringLiteral("todayBloodPressureChart")))
            chart->setValues(bloodPressure.value("week").toArray());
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
                "QPushButton:hover{background:#2563D8;}")
                .arg(done ? QStringLiteral("#2F7CF6") : QStringLiteral("#69a6ce"));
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
        if (!calendar)
            return;
        const QJsonObject days = m_dashboard.value("calendar_days").toObject();
        const QDate shown = calendar->selectedDate();
        const QDate monthStart(shown.year(), shown.month(), 1);
        const QDate monthEnd = monthStart.addMonths(1).addDays(-1);
        QTextCharFormat clearFormat;
        for (QDate date = monthStart; date <= monthEnd; date = date.addDays(1)) {
            if (!days.contains(date.toString(Qt::ISODate)))
                calendar->setDateTextFormat(date, clearFormat);
        }
        const QHash<QString, QColor> kindColors = {
            {QStringLiteral("exercise"), QColor("#2563EB")},
            {QStringLiteral("weight"), QColor("#dc554d")},
            {QStringLiteral("sleep"), QColor("#62bfd5")},
            {QStringLiteral("meal"), QColor("#ef8b52")},
            {QStringLiteral("mood"), QColor("#a26fe0")},
            {QStringLiteral("medication"), QColor("#2F7CF6")},
            {QStringLiteral("journal"), QColor("#69c99b")},
            {QStringLiteral("appointment"), QColor("#d59621")},
            {QStringLiteral("blood_pressure"), QColor("#dc554d")},
            {QStringLiteral("goal"), QColor("#22a66f")},
            {QStringLiteral("healthy-day"), QColor("#b5d9c9")}};
        for (auto it = days.begin(); it != days.end(); ++it) {
            const QDate date = QDate::fromString(it.key(), Qt::ISODate);
            if (!date.isValid())
                continue;
            const QJsonArray events = it.value().toArray();
            if (events.isEmpty()) {
                calendar->setDateTextFormat(date, clearFormat);
                continue;
            }
            QString kind = events.at(0).toString();
            if (events.size() > 1) kind = QStringLiteral("multiple");
            const QColor color = kind == QStringLiteral("multiple")
                ? QColor("#7b8490") : kindColors.value(kind, QColor("#2F7CF6"));
            QTextCharFormat format;
            format.setBackground(QColor(color.red(), color.green(), color.blue(), 70));
            format.setForeground(darkPalette ? color.lighter(150) : color.darker(130));
            format.setFontWeight(QFont::Bold);
            calendar->setDateTextFormat(date, format);
        }
        QTextCharFormat todayFormat;
        todayFormat.setFontWeight(QFont::Bold);
        todayFormat.setForeground(QColor("#2F7CF6"));
        todayFormat.setFontUnderline(true);
        todayFormat.setUnderlineColor(QColor("#2F7CF6"));
        calendar->setDateTextFormat(QDate::currentDate(), todayFormat);
        refreshCalendarDay(calendar->selectedDate());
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
        if (m_name && m_name->text() != headerSubtitle())
            m_name->setText(headerSubtitle());
        refreshProfileButton();
        setPageLabelText(QStringLiteral("profileSummary"), headerSubtitle());
        {
            QStringList hobbyNames;
            for (const QJsonValue &hobby : profile.value("hobbies").toArray())
                hobbyNames.append(hobby.toString());
            setPageLabelText(QStringLiteral("profileHobbies"),
                hobbyNames.isEmpty()
                    ? QStringLiteral("No hobbies added yet — tap Edit profile to add some.")
                    : QStringLiteral("Hobbies: %1").arg(hobbyNames.join(QStringLiteral(", "))));
        }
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
        refreshHeader();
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
                                "<span style='color:#2563EB'>●</span> Sleep")
                : QStringLiteral("<span style='color:#607386'>●</span> Awake&nbsp;&nbsp; "
                                 "<span style='color:#2563EB'>●</span> Sleep"),
            11, false, "#071f3e");
        legend->setStyleSheet(QStringLiteral(
            "font-size:12px;color:%1;background:transparent;")
            .arg(darkPalette ? QStringLiteral("#9CA3AF") : QStringLiteral("#607386")));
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
        const QJsonObject bloodPressure = m_dashboard.value("blood_pressure").toObject();
        auto *bloodPressureValue = label(
            bloodPressureSummaryText(bloodPressure), 15, true,
            bloodPressureCategoryColor(
                bloodPressure.value(QStringLiteral("category")).toString()).name());
        bloodPressureValue->setObjectName(QStringLiteral("todayBloodPressureValue"));
        bloodPressureValue->setAlignment(Qt::AlignCenter);
        heartLayout->addWidget(bloodPressureValue);
        auto *bloodPressureLegend = label(
            QStringLiteral("<span style='color:#dc554d'>●</span> Systolic&nbsp;&nbsp;"
                           "<span style='color:#2563EB'>●</span> Diastolic&nbsp;&nbsp;· mmHg (7 days)"),
            11, false, "#607386");
        bloodPressureLegend->setAlignment(Qt::AlignCenter);
        heartLayout->addWidget(bloodPressureLegend);
        auto *bloodPressureChart = new BloodPressureChart;
        bloodPressureChart->setObjectName(QStringLiteral("todayBloodPressureChart"));
        bloodPressureChart->setValues(bloodPressure.value("week").toArray());
        heartLayout->addWidget(bloodPressureChart);
        auto *logBloodPressure = actionButton(QStringLiteral("Log blood pressure"));
        connect(logBloodPressure, &QPushButton::clicked, this, [this] { addBloodPressure(); });
        heartLayout->addWidget(logBloodPressure);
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
        auto *stepsHeader = new QHBoxLayout;
        stepsHeader->addWidget(stepSummary, 1);
        auto *dailyStepsButton = new QPushButton(QStringLiteral("Daily"));
        dailyStepsButton->setObjectName(QStringLiteral("todayStepsDailyButton"));
        dailyStepsButton->setCursor(Qt::PointingHandCursor);
        connect(dailyStepsButton, &QPushButton::clicked, this, [this] {
            m_stepsDailyView = true;
            updateTodayWidgets();
        });
        stepsHeader->addWidget(dailyStepsButton);
        auto *weeklyStepsButton = new QPushButton(QStringLiteral("Weekly"));
        weeklyStepsButton->setObjectName(QStringLiteral("todayStepsWeeklyButton"));
        weeklyStepsButton->setCursor(Qt::PointingHandCursor);
        connect(weeklyStepsButton, &QPushButton::clicked, this, [this] {
            m_stepsDailyView = false;
            updateTodayWidgets();
        });
        stepsHeader->addWidget(weeklyStepsButton);
        stepsLayout->addLayout(stepsHeader);
        auto *bars = new StepsChart;
        bars->setObjectName(QStringLiteral("todayStepsChart"));
        const int stepsGoalValue = qMax(1, steps.value("goal").toInt());
        bars->setValues(m_stepsDailyView ? steps.value("day_blocks").toArray()
                                         : steps.value("week").toArray(),
                        m_stepsDailyView ? qMax(1, (stepsGoalValue + 7) / 8) : stepsGoalValue);
        stepsLayout->addWidget(bars);
        auto *logHourlySteps = actionButton(QStringLiteral("Log hourly steps"));
        logHourlySteps->setMinimumHeight(34);
        connect(logHourlySteps, &QPushButton::clicked, this, [this] { addHourlySteps(); });
        stepsLayout->addWidget(logHourlySteps);
        side->addWidget(stepsCard, 1);
        overviewRow->addLayout(side, 13);
        layoutOf(overview)->addLayout(overviewRow);
        addSection(overview, m_gridColumnCount);

        auto *recommendations = section(
            QStringLiteral("Recommended for you"), QStringLiteral("#eaf2ff"));
        const QJsonArray recItems = m_dashboard.value("personal_recommendations").toArray();
        for (int index = 0; index < 6; ++index) {
            auto *row = new QHBoxLayout;
            auto *dot = label(QStringLiteral("●"), 13, true, "#18815d");
            dot->setObjectName(QStringLiteral("todayRecDot_%1").arg(index));
            dot->setFixedWidth(18);
            row->addWidget(dot, 0, Qt::AlignTop);
            auto *texts = new QVBoxLayout;
            texts->setSpacing(1);
            auto *recTitle = label(QString(), 14, true, ink);
            recTitle->setObjectName(QStringLiteral("todayRecTitle_%1").arg(index));
            texts->addWidget(recTitle);
            auto *recDetail = label(QString(), 12, false, "#53637a");
            recDetail->setObjectName(QStringLiteral("todayRecDetail_%1").arg(index));
            texts->addWidget(recDetail);
            row->addLayout(texts, 1);
            const bool hasRec = index < recItems.size();
            dot->setVisible(hasRec);
            recTitle->setVisible(hasRec);
            recDetail->setVisible(hasRec);
            if (hasRec) {
                const QJsonObject rec = recItems.at(index).toObject();
                recTitle->setText(rec.value("title").toString());
                recDetail->setText(rec.value("detail").toString());
            }
            layoutOf(recommendations)->addLayout(row);
        }
        layoutOf(recommendations)->addWidget(label(
            m_dashboard.value("recommendations_note").toString(), 11, false, "#78839a"));
        addSection(recommendations, m_gridColumnCount);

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
        auto *ring = new ProgressRing(QColor("#2F7CF6"));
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
                "QPushButton:hover{background:#2563D8;}")
                .arg(task.value("done").toBool() ? "#2F7CF6" : "#69a6ce"));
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
            "QProgressBar::chunk{background:#2F7CF6;border-radius:9px;}")
            .arg(darkPalette ? QStringLiteral("#374151") : QStringLiteral("#e3ebf1")));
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
            .arg(darkPalette ? QStringLiteral("#374151") : QStringLiteral("#e3f2f5"),
                 darkPalette ? QStringLiteral("#eaf2f8") : QStringLiteral("#1E293B")));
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
        // Apply in-place widget state (steps Daily/Weekly toggle, summaries)
        // so the first render matches subsequent dashboard updates.
        updateTodayWidgets();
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
    QString m_extractedBackendDir;
    QString m_activePage = QStringLiteral("Today");
    QVector<QPushButton *> m_navButtons;
    QHash<QString, QString> m_lastReminder;
    QTimer *m_reminderTimer = nullptr;
    QQueue<PendingPost> m_pendingPosts;
    QString m_backupExportPath;
    QString m_historyExportPath;
    QString m_activePostPath;
    bool m_postInFlight = false;
    bool m_onboardingShown = false;
    QPushButton *m_profileButton = nullptr;
    QPushButton *m_logoutButton = nullptr;
    QFrame *m_navBar = nullptr;
    QDialog *m_loginDialog = nullptr;
    QLabel *m_loginErrorLabel = nullptr;
    QPushButton *m_loginPrimaryButton = nullptr;
    QLineEdit *m_loginPasswordEdit = nullptr;
    QList<QWidget *> m_loginInputs;
    QString m_loginPrimaryText;
    QString m_loginUsername;
    bool m_authenticated = false;
    bool m_stepsDailyView = false;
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
    app.setWindowIcon(QIcon(logoPixmap(64)));
    DashboardWindow window;
    // The window stays hidden until the login dialog accepts the
    // credentials (see the /api/auth/status handler); it is shown
    // automatically on login, on skipped auth, or if the backend fails.
    return app.exec();
}
