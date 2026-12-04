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
#include <QScreen>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QProcessEnvironment>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QUrl>
#include <QVector>
#include <QVBoxLayout>
#include <QTcpServer>
#include <QUuid>
#include <QWidget>

namespace {

const QString ink = QStringLiteral("#061d35");

QFrame *card(const QString &title, const QString &color = QStringLiteral("#ffffff"))
{
    auto *frame = new QFrame;
    frame->setObjectName(QStringLiteral("card"));
    frame->setStyleSheet(QStringLiteral(
        "QFrame#card { background:%1; border:0; border-radius:20px; }")
                             .arg(color));
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(15, 13, 15, 15);
    layout->setSpacing(8);
    if (!title.isEmpty()) {
        auto *heading = new QLabel(title);
        heading->setStyleSheet(QStringLiteral("font-size:17px;font-weight:700;color:%1;").arg(ink));
        layout->addWidget(heading);
    }
    return frame;
}

QVBoxLayout *layoutOf(QFrame *frame)
{
    return qobject_cast<QVBoxLayout *>(frame->layout());
}

QLabel *label(const QString &text, int size, bool bold = false, const QString &color = QStringLiteral("#17233c"))
{
    auto *result = new QLabel(text);
    result->setStyleSheet(QStringLiteral("font-size:%1px;font-weight:%2;color:%3;background:transparent;")
                              .arg(size)
                              .arg(bold ? 700 : 400)
                              .arg(color));
    return result;
}

QFrame *section(const QString &title, const QString &background)
{
    auto *frame = new QFrame;
    frame->setStyleSheet(QStringLiteral(
        "QFrame#section { background:%1; border-radius:28px; }").arg(background));
    frame->setObjectName(QStringLiteral("section"));
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(20, 17, 20, 19);
    layout->setSpacing(10);
    layout->addWidget(label(title, 30, true, ink));
    return frame;
}

class Avatar final : public QWidget {
public:
    explicit Avatar(QWidget *parent = nullptr) : QWidget(parent) { setFixedSize(72, 72); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setBrush(Qt::black);
        p.setPen(Qt::NoPen);
        p.drawEllipse(rect());
        p.setBrush(Qt::white);
        p.drawEllipse(QRectF(25, 16, 23, 23));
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
    void setProgress(int percent) { m_percent = qBound(0, percent, 100); update(); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal side = qMin(width() - 24, height() - 12);
        const QRectF arc((width() - side) / 2.0, 5, side, side);
        p.setPen(QPen(QColor("#cfd8ff"), 13, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 0, 180 * 16);
        p.setPen(QPen(QColor("#071f3e"), 13, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 180 * 16, -m_percent * 180 * 16 / 100);
        p.setPen(QColor("#071f3e"));
        QFont font = p.font();
        font.setPointSize(21);
        p.setFont(font);
        p.drawText(QRectF(0, height() * .28, width(), height() * .50),
                   Qt::AlignCenter, QStringLiteral("%1%").arg(m_percent));
    }

private:
    int m_percent = 50;
};

class WaterDrop final : public QWidget {
public:
    explicit WaterDrop(QWidget *parent = nullptr) : QWidget(parent) { setMinimumSize(98, 116); }
    void setProgress(int percent) { m_percent = qBound(0, percent, 100); update(); }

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
        const QRectF plot(31, 17, width() - 43, height() - 45);
        for (int i = 0; i <= 4; ++i) {
            const qreal y = plot.top() + i * plot.height() / 4;
            p.setPen(QColor("#84bde8"));
            p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
            p.setPen(QColor("#071f3e"));
            p.drawText(QRectF(0, y - 9, 27, 18), Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(12 - i * 3));
        }
        drawLine(p, plot, m_awake, QColor("#071f3e"));
        drawLine(p, plot, m_sleep, QColor("#416dff"));
        p.setPen(QColor("#071f3e"));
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
    void setValues(const QJsonArray &values) { m_values = values; update(); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal chartWidth = width() - 20;
        const qreal base = height() - 25;
        const qreal slot = chartWidth / qMax(1, m_values.size());
        for (int i = 0; i < m_values.size(); ++i) {
            const QJsonObject item = m_values.at(i).toObject();
            const qreal barHeight = qBound(8.0, item.value("count").toDouble() / 10000.0 * (height() - 48), height() - 48.0);
            const QRectF bar(10 + i * slot + slot * .16, base - barHeight, slot * .68, barHeight);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#071f3e"));
            p.drawRoundedRect(bar, 5, 5);
            p.setPen(QColor("#243c5c"));
            p.drawText(QRectF(10 + i * slot, base + 4, slot, 18), Qt::AlignCenter,
                       item.value("day").toString().left(3));
        }
    }

private:
    QJsonArray m_values;
};

class ProgressRing final : public QWidget {
public:
    explicit ProgressRing(const QColor &color, QWidget *parent = nullptr)
        : QWidget(parent), m_color(color) { setMinimumSize(200, 200); }
    void setProgress(int percent) { m_percent = qBound(0, percent, 100); update(); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal side = qMin(width(), height()) - 30;
        const QRectF arc((width() - side) / 2, (height() - side) / 2, side, side);
        p.setPen(QPen(QColor("#b28cf3"), 25, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 90 * 16, -360 * 16);
        p.setPen(QPen(m_color, 25, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arc, 90 * 16, -m_percent * 360 * 16 / 100);
        p.setPen(QColor("#17233c"));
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
        p.setPen(QPen(QColor("#071f3e"), 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);
    }
};

class DashboardWindow final : public QWidget {
public:
    DashboardWindow()
    {
        setWindowTitle(QStringLiteral("HealthTracker"));
        const QScreen *screen = QApplication::primaryScreen();
        const int windowHeight = screen
                                     ? qMax(680, qMin(1240, screen->availableGeometry().height() - 48))
                                     : 1080;
        resize(790, windowHeight);
        setMinimumWidth(760);
        setMaximumWidth(820);
        setObjectName(QStringLiteral("dashboardRoot"));
        setStyleSheet(QStringLiteral(
            "QWidget { font-family:'Segoe UI'; color:#071f3e; }"
            "QWidget#dashboardRoot { background:#ffffff; }"
            "QScrollArea, QScrollArea QWidget#qt_scrollarea_viewport { background:#ffffff; border:0; }"
            "QScrollBar:vertical { width:8px; background:#f4f6fb; margin:4px 0; border-radius:4px; }"
            "QScrollBar::handle:vertical { background:#bbc7db; border-radius:4px; min-height:40px; }"));
        m_network = new QNetworkAccessManager(this);
        m_backend = new QProcess(this);
        auto *root = new QVBoxLayout(this);
        root->setContentsMargins(18, 19, 18, 16);
        root->setSpacing(12);

        auto *header = new QHBoxLayout;
        auto *avatar = new Avatar;
        auto *welcome = new QVBoxLayout;
        m_greeting = label(QStringLiteral("Good Morning"), 29, true, "#050505");
        m_name = label(QStringLiteral("USER"), 16, true, "#777777");
        welcome->addWidget(m_greeting);
        welcome->addWidget(m_name);
        welcome->setSpacing(0);
        header->addWidget(avatar);
        header->addLayout(welcome);
        header->addStretch();
        root->addLayout(header);

        m_status = label(QStringLiteral("Starting your local dashboard…"), 10, false, "#78839a");
        m_status->setAlignment(Qt::AlignRight);
        root->addWidget(m_status);
        m_scroll = new QScrollArea;
        m_scroll->setWidgetResizable(true);
        m_scroll->setFrameShape(QFrame::NoFrame);
        m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_content = new QWidget;
        m_sections = new QVBoxLayout(m_content);
        m_sections->setContentsMargins(0, 0, 0, 0);
        m_sections->setSpacing(18);
        m_scroll->setWidget(m_content);
        root->addWidget(m_scroll);
        if (screen)
            move(screen->availableGeometry().center() - rect().center());

        connect(m_network, &QNetworkAccessManager::finished, this, [this](QNetworkReply *reply) {
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QByteArray body = reply->readAll();
            const QString path = reply->request().url().path();
            reply->deleteLater();
            if (path == QStringLiteral("/api/shutdown"))
                return;
            if (status >= 200 && status < 300) {
                m_retryCount = 0;
                if (path == QStringLiteral("/api/health")) {
                    get(QStringLiteral("/api/dashboard"));
                } else {
                    const QJsonDocument document = QJsonDocument::fromJson(body);
                    if (document.isObject()) {
                        m_dashboard = document.object();
                        renderDashboard();
                        m_status->setText(QStringLiteral("All set · your data stays on this device"));
                    }
                }
            } else if (path == QStringLiteral("/api/health") && m_retryCount++ < 40) {
                QTimer::singleShot(250, this, [this] { get(QStringLiteral("/api/health")); });
            } else {
                m_status->setText(QStringLiteral("Could not load the local health service. Close and reopen the app to retry."));
            }
        });
        startBackend();
    }

protected:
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
        const QString bundledBackend = QDir(appDirectory).filePath(QStringLiteral("HealthTrackerAPI.exe"));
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

    void post(const QString &path, const QJsonObject &body)
    {
        const QUrl url(QStringLiteral("http://127.0.0.1:%1%2").arg(m_port).arg(path));
        QNetworkRequest request(url);
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        m_network->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
        m_status->setText(QStringLiteral("Saving your update…"));
    }

    void clearSections()
    {
        while (QLayoutItem *item = m_sections->takeAt(0)) {
            if (item->widget()) item->widget()->deleteLater();
            delete item;
        }
    }

    void renderDashboard()
    {
        clearSections();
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
            QStringLiteral("qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #b3efee,stop:1 #91acd9)"));
        auto *overviewRow = new QHBoxLayout;
        overviewRow->setSpacing(10);

        auto *sleepCard = card(QStringLiteral("Sleep"), QStringLiteral("#72b8ef"));
        sleepCard->setMinimumWidth(280);
        auto *sleepContent = layoutOf(sleepCard);
        auto *legend = label(
            QStringLiteral("<span style='color:#071f3e'>●</span> Awake&nbsp;&nbsp; "
                           "<span style='color:#416dff'>●</span> Sleep"),
            11, false, "#071f3e");
        legend->setStyleSheet(QStringLiteral(
            "font-size:11px;color:#071f3e;background:transparent;"));
        sleepContent->addWidget(legend);
        auto *trend = new TrendChart;
        trend->setSeries(sleep.value("labels").toArray(), sleep.value("awake_hours").toArray(),
                         sleep.value("sleep_hours").toArray());
        sleepContent->addWidget(trend, 1);
        overviewRow->addWidget(sleepCard, 11);

        auto *side = new QVBoxLayout;
        side->setSpacing(9);
        auto *stats = new QHBoxLayout;
        stats->setSpacing(9);
        auto *heartCard = card(QStringLiteral("Heart Rate"), QStringLiteral("#67adec"));
        auto *heartLayout = layoutOf(heartCard);
        heartLayout->addWidget(
            label(QStringLiteral("%1 BPM").arg(heart.value("bpm").toInt()), 21, true, ink),
            0, Qt::AlignCenter);
        heartLayout->addWidget(new HeartTrace);
        stats->addWidget(heartCard, 1);

        auto *calorieCard = card(QStringLiteral("Calories"), QStringLiteral("#5d9fe8"));
        auto *calorieLayout = layoutOf(calorieCard);
        auto *calorieGauge = new CalorieGauge;
        const int calorieGoal = qMax(1, calories.value("goal").toInt());
        const int calorieProgress = qBound(
            0, calories.value("burned").toInt() * 100 / calorieGoal, 100);
        calorieGauge->setProgress(calorieProgress);
        calorieLayout->addWidget(calorieGauge, 1, Qt::AlignCenter);
        auto *burned = label(
            QStringLiteral("%1 kcal burned").arg(calories.value("burned").toInt()),
            12, true, ink);
        burned->setAlignment(Qt::AlignCenter);
        calorieLayout->addWidget(burned);
        stats->addWidget(calorieCard, 1);
        side->addLayout(stats);

        auto *stepsCard = card(QStringLiteral("Steps Taken"), QStringLiteral("#5da3ed"));
        auto *stepsLayout = layoutOf(stepsCard);
        auto *stepSummary = label(QStringLiteral("Today  %1 steps   ·   Goal  %2")
                                         .arg(steps.value("today").toInt())
                                         .arg(steps.value("goal").toInt()), 10, false, ink);
        stepsLayout->addWidget(stepSummary);
        auto *bars = new StepsChart;
        bars->setValues(steps.value("week").toArray());
        stepsLayout->addWidget(bars);
        side->addWidget(stepsCard, 1);
        overviewRow->addLayout(side, 13);
        layoutOf(overview)->addLayout(overviewRow);
        m_sections->addWidget(overview);

        auto *activities = section(
            QStringLiteral("Activities"),
            QStringLiteral("qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #91aed9,stop:1 #e7b6f1)"));
        auto *activityRow = new QHBoxLayout;
        activityRow->setSpacing(12);
        auto *progressCard = card(QString(), QStringLiteral("#8b73e5"));
        progressCard->setMinimumWidth(275);
        auto *progressLayout = layoutOf(progressCard);
        auto *ring = new ProgressRing(QColor("#5b16e8"));
        ring->setProgress(taskProgress);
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
                "QPushButton{text-align:left;padding:10px 15px;border:0;border-radius:23px;background:%1;color:white;font-size:15px;font-weight:700;}"
                "QPushButton:hover{background:#873fff;}")
                                      .arg(task.value("done").toBool() ? "#681de9" : "#9252fa"));
            const QString taskId = task.value("id").toString();
            connect(button, &QPushButton::clicked, this, [this, taskId] {
                post(QStringLiteral("/api/tasks/%1/toggle").arg(taskId), {});
            });
            tasksLayout->addWidget(button);
        }
        activityRow->addWidget(tasksCard, 13);
        layoutOf(activities)->addLayout(activityRow);
        m_sections->addWidget(activities);

        auto *body = section(
            QStringLiteral("Body Watch"),
            QStringLiteral("qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #ffa0a1,stop:1 #ffcba7)"));
        auto *bodyRow = new QHBoxLayout;
        bodyRow->setSpacing(12);

        auto *burnCard = card(QString(), QStringLiteral("#ff7b78"));
        auto *burnLayout = layoutOf(burnCard);
        auto *fire = label(QStringLiteral("🔥"), 68);
        fire->setAlignment(Qt::AlignCenter);
        burnLayout->addStretch();
        burnLayout->addWidget(fire);
        burnLayout->addStretch();
        burnLayout->addWidget(label(QStringLiteral("Calories Burned"), 23, true, ink), 0, Qt::AlignCenter);
        auto *calorieBar = new QProgressBar;
        calorieBar->setRange(0, calorieGoal);
        calorieBar->setValue(calories.value("burned").toInt());
        calorieBar->setTextVisible(false);
        calorieBar->setFixedHeight(18);
        calorieBar->setStyleSheet(QStringLiteral(
            "QProgressBar{border:0;background:#ff634d;border-radius:9px;}"
            "QProgressBar::chunk{background:#ff3038;border-radius:9px;}"));
        burnLayout->addWidget(calorieBar);
        bodyRow->addWidget(burnCard, 11);

        auto *bodySide = new QVBoxLayout;
        bodySide->setSpacing(10);
        auto *waterCard = card(QStringLiteral("Hydration"), QStringLiteral("#ff8178"));
        auto *waterLayout = layoutOf(waterCard);
        const int consumed = hydration.value("intake_ml").toInt();
        const int waterGoal = hydration.value("goal_ml").toInt();
        auto *waterRow = new QHBoxLayout;
        auto *drop = new WaterDrop;
        drop->setProgress(qBound(0, consumed * 100 / qMax(1, waterGoal), 100));
        waterRow->addWidget(drop);
        auto *waterInfo = new QVBoxLayout;
        waterInfo->addWidget(label(QStringLiteral("%1 mL").arg(consumed), 21, true, ink));
        waterInfo->addWidget(label(QStringLiteral("of %1 mL daily goal").arg(waterGoal),
                                   11, false, ink));
        auto *waterProgress = new QProgressBar;
        waterProgress->setRange(0, qMax(1, waterGoal));
        waterProgress->setValue(consumed);
        waterProgress->setFormat(QStringLiteral("%p%"));
        waterProgress->setFixedHeight(17);
        waterProgress->setStyleSheet(QStringLiteral(
            "QProgressBar{border:0;background:#ffb4a8;border-radius:8px;text-align:center;color:#071f3e;}"
            "QProgressBar::chunk{background:#ff4548;border-radius:8px;}"));
        waterInfo->addWidget(waterProgress);
        auto *addWater = new QPushButton(QStringLiteral("+  Add 250 mL"));
        addWater->setStyleSheet(QStringLiteral(
            "QPushButton{background:#ffe0dc;color:#c54742;border:0;border-radius:12px;padding:9px;font-weight:700;}"
            "QPushButton:hover{background:#ffd2ce;}"));
        connect(addWater, &QPushButton::clicked, this, [this] {
            post(QStringLiteral("/api/hydration"), {{QStringLiteral("amount_ml"), 250}});
        });
        waterInfo->addWidget(addWater);
        waterRow->addLayout(waterInfo, 1);
        waterLayout->addLayout(waterRow);
        bodySide->addWidget(waterCard, 3);

        auto *foodCard = card(QString(), QStringLiteral("#ff887d"));
        auto *foodRow = new QHBoxLayout;
        foodRow->setSpacing(7);
        const QString mealIcons[] = {
            QStringLiteral("🥑"), QStringLiteral("🥗"), QStringLiteral("🥣")};
        const QJsonArray meals = m_dashboard.value("nutrition").toArray();
        for (int i = 0; i < meals.size(); ++i) {
            const QJsonValue value = meals.at(i);
            const QJsonObject meal = value.toObject();
            auto *mealCard = new QFrame;
            mealCard->setStyleSheet(QStringLiteral("background:#ff887d;border:0;border-radius:15px;"));
            auto *mealLayout = new QVBoxLayout(mealCard);
            mealLayout->setContentsMargins(5, 6, 5, 7);
            auto *icon = label(mealIcons[i % 3], 30);
            icon->setAlignment(Qt::AlignCenter);
            mealLayout->addWidget(icon);
            auto *mealName = label(meal.value("meal").toString(), 10, true, ink);
            mealName->setAlignment(Qt::AlignCenter);
            mealLayout->addWidget(mealName);
            auto *mealCalories = label(QStringLiteral("%1 kcal").arg(meal.value("calories").toInt()),
                                       10, false, ink);
            mealCalories->setAlignment(Qt::AlignCenter);
            mealLayout->addWidget(mealCalories);
            foodRow->addWidget(mealCard, 1);
        }
        layoutOf(foodCard)->addLayout(foodRow);
        bodySide->addWidget(foodCard, 2);
        bodyRow->addLayout(bodySide, 13);
        layoutOf(body)->addLayout(bodyRow);
        m_sections->addWidget(body);
        m_sections->addStretch();
        QTimer::singleShot(0, m_scroll, [this] {
            m_scroll->verticalScrollBar()->setValue(0);
        });
    }

    QNetworkAccessManager *m_network = nullptr;
    QProcess *m_backend = nullptr;
    QLabel *m_greeting = nullptr;
    QLabel *m_name = nullptr;
    QLabel *m_status = nullptr;
    QScrollArea *m_scroll = nullptr;
    QWidget *m_content = nullptr;
    QVBoxLayout *m_sections = nullptr;
    QJsonObject m_dashboard;
    QString m_shutdownToken;
    quint16 m_port = 0;
    int m_retryCount = 0;
};

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    DashboardWindow window;
    window.show();
    return app.exec();
}
