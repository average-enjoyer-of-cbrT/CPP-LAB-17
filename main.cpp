#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QFileDialog>
#include <QMessageBox>
#include <QComboBox>
#include <QStatusBar>
#include <QDebug>
#include "filter2d.h"
#include "imageinfowidget.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr) : QMainWindow(parent) {
        setupUI();
        createTestImage();
    }

private slots:
    void loadImage() {
        QString fileName = QFileDialog::getOpenFileName(this,
                                                        "Открыть изображение", "",
                                                        "Images (*.png *.jpg *.jpeg *.bmp)");

        if (!fileName.isEmpty()) {
            originalImage.load(fileName);
            if (!originalImage.isNull()) {
                processedImage = originalImage;
                updateDisplay();
            }
        }
    }

    void applyFilter() {
        if (originalImage.isNull()) {
            QMessageBox::warning(this, "Предупреждение",
                                 "Сначала загрузите изображение!");
            return;
        }

        processedImage = originalImage.copy();

        QString filterType = filterCombo->currentText();
        double *kernel = nullptr;
        size_t kSize = 3;

        if (filterType == "Размытие") {
            kSize = 9;
            kernel = createGaussianKernel(kSize, 4.0);
        } else if (filterType == "Повышение резкости") {
            kernel = createSharpenKernel();
        } else if (filterType == "Выделение краев") {
            kernel = createSobelXKernel();
        }

        if (kernel) {
            statusBar()->showMessage("Применение фильтра...");
            filter2D(processedImage, kernel, kSize, kSize);
            delete[] kernel;
            statusBar()->showMessage("Фильтр применен успешно!", 3000);
            updateDisplay();
        }
    }

    void resetImage() {
        if (!originalImage.isNull()) {
            processedImage = originalImage.copy();
            updateDisplay();
        }
    }

private:
    void setupUI() {
        QWidget *centralWidget = new QWidget(this);
        QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);

        QWidget *imagePanel = new QWidget();
        QVBoxLayout *imageLayout = new QVBoxLayout(imagePanel);

        QLabel *originalTitle = new QLabel("Оригинал:");
        originalTitle->setStyleSheet("font-weight: bold; font-size: 14px;");
        originalLabel = new QLabel();
        originalLabel->setMinimumSize(300, 300);
        originalLabel->setScaledContents(false);
        originalLabel->setAlignment(Qt::AlignCenter);
        originalLabel->setStyleSheet("QLabel { background-color: #f0f0f0; border: 2px solid #ccc; }");

        QLabel *processedTitle = new QLabel("После фильтрации:");
        processedTitle->setStyleSheet("font-weight: bold; font-size: 14px;");
        processedLabel = new QLabel();
        processedLabel->setMinimumSize(300, 300);
        processedLabel->setScaledContents(false);
        processedLabel->setAlignment(Qt::AlignCenter);
        processedLabel->setStyleSheet("QLabel { background-color: #f0f0f0; border: 2px solid #ccc; }");

        imageLayout->addWidget(originalTitle);
        imageLayout->addWidget(originalLabel, 1);
        imageLayout->addWidget(processedTitle);
        imageLayout->addWidget(processedLabel, 1);

        QWidget *controlPanel = new QWidget();
        QVBoxLayout *controlLayout = new QVBoxLayout(controlPanel);
        controlPanel->setMaximumWidth(350);

        QPushButton *loadBtn = new QPushButton("Загрузить изображение");
        connect(loadBtn, &QPushButton::clicked, this, &MainWindow::loadImage);

        filterCombo = new QComboBox();
        filterCombo->addItem("Размытие");
        filterCombo->addItem("Повышение резкости");
        filterCombo->addItem("Выделение краев");

        QPushButton *applyBtn = new QPushButton("Применить фильтр");
        applyBtn->setStyleSheet("QPushButton { background-color: #4CAF50; color: white; font-weight: bold; padding: 8px; }");
        connect(applyBtn, &QPushButton::clicked, this, &MainWindow::applyFilter);

        QPushButton *resetBtn = new QPushButton("Сбросить");
        connect(resetBtn, &QPushButton::clicked, this, &MainWindow::resetImage);

        infoWidget = new ImageInfoWidget();
        QScrollArea *scrollArea = new QScrollArea();
        scrollArea->setWidget(infoWidget);
        scrollArea->setWidgetResizable(true);

        controlLayout->addWidget(loadBtn);
        controlLayout->addWidget(new QLabel("Выберите фильтр:"));
        controlLayout->addWidget(filterCombo);
        controlLayout->addWidget(applyBtn);
        controlLayout->addWidget(resetBtn);
        controlLayout->addSpacing(20);
        controlLayout->addWidget(scrollArea, 1);

        mainLayout->addWidget(imagePanel, 1);
        mainLayout->addWidget(controlPanel);

        setCentralWidget(centralWidget);
        setWindowTitle("Демонстрация фильтрации изображений");
        resize(1200, 700);

        statusBar()->showMessage("Готов к работе");
    }

    void createTestImage() {
        originalImage = QImage(400, 400, QImage::Format_RGB32);
        originalImage.fill(Qt::white);

        for (int y = 0; y < 400; ++y) {
            for (int x = 0; x < 400; ++x) {
                int dx1 = x - 100;
                int dy1 = y - 100;
                int dx2 = x - 300;
                int dy2 = y - 300;

                if (dx1 * dx1 + dy1 * dy1 < 3600) {
                    originalImage.setPixel(x, y, qRgb(255, 100, 100));
                }
                if (dx2 * dx2 + dy2 * dy2 < 3600) {
                    originalImage.setPixel(x, y, qRgb(100, 100, 255));
                }

                if (x > 150 && x < 250 && y > 150 && y < 250) {
                    int val = (x - 150) * 255 / 100;
                    originalImage.setPixel(x, y, qRgb(val, 200, 255 - val));
                }
            }
        }

        processedImage = originalImage.copy();
        updateDisplay();
    }

    void updateDisplay() {
        QPixmap origPixmap = QPixmap::fromImage(originalImage);
        QPixmap procPixmap = QPixmap::fromImage(processedImage);

        originalLabel->setPixmap(origPixmap.scaled(
            originalLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        processedLabel->setPixmap(procPixmap.scaled(
            processedLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));

        infoWidget->setImage(processedImage);
    }

    QImage originalImage;
    QImage processedImage;
    QLabel *originalLabel;
    QLabel *processedLabel;
    QComboBox *filterCombo;
    ImageInfoWidget *infoWidget;
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    qDebug() << "=== Демонстрация функционала фильтрации изображений ===";
    qDebug() << "Создание тестового изображения...";

    QImage testImage(200, 200, QImage::Format_RGB32);
    testImage.fill(Qt::white);

    for (int y = 80; y < 120; ++y) {
        for (int x = 80; x < 120; ++x) {
            testImage.setPixel(x, y, qRgb(255, 0, 0));
        }
    }

    qDebug() << "Применение фильтра размытия по Гауссу...";
    double *gaussKernel = createGaussianKernel(5, 1.5);
    filter2D(testImage, gaussKernel, 5, 5);
    delete[] gaussKernel;
    qDebug() << "Фильтр применен успешно!";

    qDebug() << "\nДемонстрация ImageInfoWidget:";
    ImageInfoWidget infoWidget;
    infoWidget.setImage(testImage);
    qDebug() << "Информация о изображении отображена";

    qDebug() << "\n=== Запуск GUI приложения ===\n";

    MainWindow window;
    window.show();

    return app.exec();
}

#include "main.moc"
