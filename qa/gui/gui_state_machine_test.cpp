
#include <QtTest/QtTest>

#include <QApplication>
#include <QComboBox>
#include <QFileDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTest>

#include "gui/main_window.hpp"
#include "gui/pages.hpp"
#include "gui/project_model.hpp"

#include "hsa/assessment.hpp"
#include "hsa/configuration.hpp"
#include "hsa/csv_io.hpp"
#include "hsa/extrapolation.hpp"
#include "hsa/pipeline.hpp"
#include "hsa/rainflow.hpp"
#include "hsa/sn_curve.hpp"
#include "hsa/stress_history.hpp"
#include "hsa/thickness.hpp"

#include <filesystem>
#include <fstream>
#include <random>
#include <string>

using namespace hsa;
using namespace hsa::gui;

namespace fs = std::filesystem;

class GuiStateMachineTest : public QObject {
    Q_OBJECT

private:
    QApplication* app_{nullptr};
    MainWindow* window_{nullptr};
    ProjectModel* model_{nullptr};
    std::mt19937 rng_{0x48534155ULL}; // "HSAUAQ" seed

    // ------------------------------------------------------------------
    // Helpers
    // ------------------------------------------------------------------
    void settle() {
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QApplication::processEvents(QEventLoop::AllEvents, 50);
        QThread::msleep(50);
        QApplication::processEvents(QEventLoop::AllEvents, 50);
    }

    // Create a small valid CSV stress history in a temp dir.
    fs::path createTempCsv(const std::string& name, int nSamples,
                           bool valid = true) {
        fs::path dir = fs::temp_directory_path() / "hsa_gui_qa";
        fs::create_directories(dir);
        fs::path p = dir / (name + ".csv");
        std::ofstream o(p);
        o << "time_s,s04,s09,s10,s14\n";
        double t = 0.0;
        double base = 50.0;
        double amp = 30.0;
        double freq = 0.5;
        for (int i = 0; i < nSamples; ++i) {
            double hs = base + amp * std::sin(freq * i * 0.2);
            auto f = [&](double x) { return hs + (i % 3) * x; };
            o << std::setprecision(10) << t << "," << f(0.4) << "," << f(0.9)
              << "," << f(1.0) << "," << f(1.4) << "\n";
            t += 0.05;
        }
        return p;
    }

    // Navigate to a page by index and wait for it to settle.
    void goTo(int pageIndex) {
        window_->showPage(pageIndex);
        settle();
        QCOMPARE(window_->stack()->currentIndex(), pageIndex);
    }

    // Find a QComboBox on the current page by testing each visible combo.
    QComboBox* findComboByIndex(int which) {
        QWidget* page = window_->stack()->currentWidget();
        if (!page) return nullptr;
        auto combos = page->findChildren<QComboBox*>();
        if (which >= 0 && which < (int)combos.size()) return combos[which];
        return nullptr;
    }

    // Change a combo box to a given index and record via signal spy.
    void changeCombo(QComboBox* cb, int index) {
        QSignalSpy cbChanged(cb, &QComboBox::currentIndexChanged);
        cb->setCurrentIndex(index);
        settle();
        QVERIFY(cbChanged.wait(1000));
    }

    // ------------------------------------------------------------------
    // Valid CSV content for valid import tests
    // ------------------------------------------------------------------
    fs::path makeValidCsv() {
        return createTempCsv("valid_200", 200, true);
    }

private slots:
    // ------------------------------------------------------------------
    // INIT / CLEANUP
    // ------------------------------------------------------------------
    void initTestCase() {
        int argc = 0;
        app_ = new QApplication(argc, nullptr);
        window_ = new MainWindow();
        model_ = window_->model(); // access via friend or public? - use window API
        // window_ exposes showPage publicly; model_ accessed through window_
        QVERIFY(window_ != nullptr);
        settle();
    }

    void cleanupTestCase() {
        if (window_) {
            window_->close();
            delete window_;
            window_ = nullptr;
        }
        if (app_) {
            delete app_;
            app_ = nullptr;
        }
    }

    // ------------------------------------------------------------------
    // TEST 1: Application launches and shows Overview page
    // ------------------------------------------------------------------
    void testLaunchAndOverview() {
        goTo((int)PageIndex::Overview);
        QVERIFY(window_->stack()->currentIndex() == (int)PageIndex::Overview);
        // No crash, no assertion failure
    }

    // ------------------------------------------------------------------
    // TEST 2: Navigate through all 12 pages (valid transitions)
    // ------------------------------------------------------------------
    void testNavigateAllPages() {
        for (int i = 0; i < 12; ++i) {
            goTo(i);
        }
    }

    // ------------------------------------------------------------------
    // TEST 3: Change theme (light <-> dark)
    // ------------------------------------------------------------------
    void testThemeToggle() {
        goTo((int)PageIndex::Overview);
        // Click theme button - find it in top toolbar
        QWidget* page = window_->stack()->currentWidget();
        (void)page;
        // Use menu action or theme button
        // Theme toggle is in toolbar; find QPushButton themed
        auto buttons =
            window_->findChildren<QPushButton*>(QString(),
                                               Qt::FindDirectChildrenOnly);
        (void)buttons;
        // Simpler: use keyboard shortcut Ctrl+Shift+T if defined, or
        // navigate to Settings and change theme combo
        goTo((int)PageIndex::Settings);
        // Find theme combo in settings page
        auto combos = window_->stack()->currentWidget()
                          ->findChildren<QComboBox*>();
        if (!combos.isEmpty()) {
            QSignalSpy spy(combos.first(), &QComboBox::currentIndexChanged);
            combos.first()->setCurrentIndex(1); // dark
            settle();
            QVERIFY(spy.wait(1000));
            combos.first()->setCurrentIndex(0); // back to light
            settle();
            QVERIFY(spy.wait(1000));
        }
    }

    // ------------------------------------------------------------------
    // TEST 4: Import valid dataset through file dialog (simulate by
    // directly calling loadDataset on model via window API)
    // ------------------------------------------------------------------
    void testImportValidDataset() {
        fs::path csv = makeValidCsv();
        // We cannot easily drive QFileDialog headlessly; instead call the
        // model directly to simulate successful import.
        QString path = QString::fromStdWString(csv.wstring());
        QString error;
        bool ok = window_->model()->loadDataset(path, &error);
        QVERIFY(ok);
        QVERIFY(window_->model()->hasDataset());
        QVERIFY(window_->model()->preview().rows.size() > 0);
        settle();
        // Ready indicator should reflect dataset
        goTo((int)PageIndex::RunAssessment);
        QVERIFY(window_->findChildren<QPushButton*>().size() > 0);
    }

    // ------------------------------------------------------------------
    // TEST 5: Invalid CSV rejected (missing columns, NaN, non-monotonic)
    // ------------------------------------------------------------------
    void testRejectInvalidDataset() {
        // Missing columns
        fs::path dir = fs::temp_directory_path() / "hsa_gui_qa";
        fs::create_directories(dir);
        fs::path bad = dir / "bad_missing.csv";
        std::ofstream o(bad);
        o << "time_s,s04,s09\n0,1,2\n0.1,3,4\n";
        QString path = QString::fromStdWString(bad.wstring());
        QString error;
        bool ok = window_->model()->loadDataset(path, &error);
        QVERIFY(!ok || error.size() > 0);
        // NaN
        fs::path bad2 = dir / "bad_nan.csv";
        std::ofstream o2(bad2);
        o2 << "time_s,s04,s09,s10,s14\n0,NaN,2,3,4\n0.1,5,6,7,8\n";
        path = QString::fromStdWString(bad2.wstring());
        ok = window_->model()->loadDataset(path, &error);
        QVERIFY(!ok);
        // Non-monotonic
        fs::path bad3 = dir / "bad_nonmono.csv";
        std::ofstream o3(bad3);
        o3 << "time_s,s04,s09,s10,s14\n0,1,2,3,4\n0.1,5,6,7,8\n0.05,9,10,11,12\n";
        path = QString::fromStdWString(bad3.wstring());
        ok = window_->model()->loadDataset(path, &error);
        QVERIFY(!ok);
    }

    // ------------------------------------------------------------------
    // TEST 6: Run assessment end-to-end via GUI
    // ------------------------------------------------------------------
    void testRunAssessmentViaGui() {
        fs::path csv = makeValidCsv();
        QString path = QString::fromStdWString(csv.wstring());
        QString error;
        QVERIFY(window_->model()->loadDataset(path, &error));
        goTo((int)PageIndex::RunAssessment);
        auto buttons = window_->findChildren<QPushButton*>();
        bool foundRun = false;
        for (auto* b : buttons) {
            if (b->text().contains("Run", Qt::CaseInsensitive)) {
                QSignalSpy clicked(b, &QPushButton::clicked);
                b->click();
                settle();
                QVERIFY(clicked.wait(5000));
                foundRun = true;
                break;
            }
        }
        QVERIFY(foundRun);
        // After run, results should be available
        QVERIFY(window_->model()->hasResult());
    }

    // ------------------------------------------------------------------
    // TEST 7: Generate report
    // ------------------------------------------------------------------
    void testGenerateReport() {
        QVERIFY(window_->model()->hasResult());
        goTo((int)PageIndex::Results);
        auto buttons = window_->findChildren<QPushButton*>();
        bool foundReport = false;
        for (auto* b : buttons) {
            if (b->text() == "Generate report") {
                QSignalSpy clicked(b, &QPushButton::clicked);
                b->click();
                settle();
                QVERIFY(clicked.wait(5000));
                foundReport = true;
                break;
            }
        }
        QVERIFY(foundReport);
        QVERIFY(!window_->model()->lastReportHtml().isEmpty());
    }

    // ------------------------------------------------------------------
    // TEST 8: Invalid transitions - run without dataset should be disabled
    // ------------------------------------------------------------------
    void testRunDisabledWithoutDataset() {
        // Reset: new model state - create fresh window
        delete window_;
        window_ = new MainWindow();
        settle();
        goTo((int)PageIndex::RunAssessment);
        auto buttons = window_->findChildren<QPushButton*>();
        bool runEnabled = false;
        for (auto* b : buttons) {
            if (b->text().contains("Run", Qt::CaseInsensitive)) {
                runEnabled = b->isEnabled();
                break;
            }
        }
        QVERIFY(!runEnabled); // should be disabled without dataset
        delete window_;
        window_ = new MainWindow();
        settle();
    }

    // ------------------------------------------------------------------
    // TEST 9: Open/close project (save/load cycle)
    // ------------------------------------------------------------------
    void testProjectSaveLoad() {
        fs::path csv = makeValidCsv();
        QString path = QString::fromStdWString(csv.wstring());
        QString error;
        QVERIFY(window_->model()->loadDataset(path, &error));
        goTo((int)PageIndex::RunAssessment);
        auto buttons = window_->findChildren<QPushButton*>();
        for (auto* b : buttons) {
            if (b->text().contains("Run", Qt::CaseInsensitive)) {
                QSignalSpy clicked(b, &QPushButton::clicked);
                b->click();
                settle();
                QVERIFY(clicked.wait(5000));
                break;
            }
        }
        QVERIFY(window_->model()->hasResult());
        // Save project
        fs::path proj = fs::temp_directory_path() / "hsa_gui_qa" /
                        ("test_project_" + std::to_string(rng_()) + ".json");
        QString projPath = QString::fromStdWString(proj.wstring());
        QVERIFY(window_->model()->saveProject(projPath, &error));
        // Create new window and load
        delete window_;
        window_ = new MainWindow();
        settle();
        QVERIFY(window_->model()->openProject(projPath, &error));
        QVERIFY(window_->model()->hasDataset());
        QVERIFY(window_->model()->hasResult());
        delete window_;
        window_ = new MainWindow();
        settle();
    }

    // ------------------------------------------------------------------
    // TEST 10: Randomized action sequence (100 actions)
    // ------------------------------------------------------------------
    void testRandomizedActionSequence() {
        // Fresh window
        delete window_;
        window_ = new MainWindow();
        settle();

        fs::path csv = makeValidCsv();
        QString csvPath = QString::fromStdWString(csv.wstring());
        QString error;
        QVERIFY(window_->model()->loadDataset(csvPath, &error));

        std::uniform_int_distribution<int> actionDist(0, 6);
        for (int step = 0; step < 100; ++step) {
            int action = actionDist(rng_);
            switch (action) {
            case 0: // Navigate random page
                goTo(rng_() % 12);
                break;
            case 1: // Change theme via settings
                goTo((int)PageIndex::Settings);
                {
                    auto combos =
                        window_->stack()->currentWidget()
                            ->findChildren<QComboBox*>();
                    if (!combos.isEmpty()) {
                        int idx = rng_() % combos.first()->count();
                        changeCombo(combos.first(), idx);
                    }
                }
                break;
            case 2: // Re-run assessment if dataset exists
                if (window_->model()->hasDataset()) {
                    goTo((int)PageIndex::RunAssessment);
                    auto btns = window_->findChildren<QPushButton*>();
                    for (auto* b : btns) {
                        if (b->text().contains("Run", Qt::CaseInsensitive)) {
                            QSignalSpy clicked(b, &QPushButton::clicked);
                            b->click();
                            settle();
                            clicked.wait(5000);
                            break;
                        }
                    }
                }
                break;
            case 3: // Generate report if result exists
                if (window_->model()->hasResult()) {
                    goTo((int)PageIndex::Results);
                    auto btns = window_->findChildren<QPushButton*>();
                    for (auto* b : btns) {
                        if (b->text() == "Generate report") {
                            QSignalSpy clicked(b, &QPushButton::clicked);
                            b->click();
                            settle();
                            clicked.wait(5000);
                            break;
                        }
                    }
                }
                break;
            case 4: // Change configuration parameter
                goTo((int)PageIndex::Configuration);
                {
                    auto dbs = window_->stack()->currentWidget()
                                   ->findChildren<QDoubleSpinBox*>();
                    if (!dbs.isEmpty()) {
                        QSignalSpy spy(dbs.first(),
                                       &QDoubleSpinBox::valueChanged);
                        dbs.first()->setValue(dbs.first()->value() + 5.0);
                        settle();
                        spy.wait(1000);
                    }
                }
                break;
            case 5: // Change dropdown
                goTo((int)PageIndex::Configuration);
                {
                    auto combos =
                        window_->stack()->currentWidget()
                            ->findChildren<QComboBox*>();
                    if (!combos.isEmpty()) {
                        int idx = rng_() % combos.first()->count();
                        changeCombo(combos.first(), idx);
                    }
                }
                break;
            case 6: // Go back to overview
                goTo((int)PageIndex::Overview);
                break;
            }
            // No crash, no assertion failure expected
        }
        QVERIFY(true); // survived 100 random actions
    }
};

QTEST_MAIN(GuiStateMachineTest)
#include "gui_state_machine_test.moc"
