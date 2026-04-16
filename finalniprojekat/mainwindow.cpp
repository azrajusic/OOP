    #include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QElapsedTimer>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QApplication>
#include <QGraphicsTextItem>
#include <QGraphicsRectItem>
#include <QGraphicsLineItem>
#include <QPen>
#include <QVector>
#include <QRegularExpression>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);


    if (!connectToDatabase()) {
        QApplication::quit();
    }


    scene = new QGraphicsScene(this);
    ui->graphicsView->setScene(scene);


    connect(ui->gant, &QPushButton::clicked, this, &MainWindow::on_gant_clicked);
}

bool MainWindow::connectToDatabase()
{
    db = QSqlDatabase::addDatabase("QODBC");
    db.setHostName("localhost");
    db.setDatabaseName("projekat");
    db.setUserName("root");
    db.setPassword("1234");

    if (!db.open()) {
        QMessageBox::critical(this, "Greška", "Ne mogu se povezati na bazu: " + db.lastError().text());
        return false;
    }

    QMessageBox::information(this, "Konekcija", "Uspješno povezan sa bazom podataka!");
    return true;
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_OK_clicked()
{
    QString ime = ui->ime->text().trimmed();
    QString prezime = ui->prezime->text().trimmed();
    QString jmbg = ui->jmbg->text().trimmed();

    if (ime.isEmpty() || prezime.isEmpty() || jmbg.isEmpty()) {
        QMessageBox::warning(this, "Greška", "Sva polja moraju biti popunjena.");
        return;
    }

    QRegularExpression regex("^\\d{13}$");
    if (!regex.match(jmbg).hasMatch()) {
        QMessageBox::warning(this, "Greška", "JMBG mora sadržavati tačno 13 brojeva i ne smije sadržavati slova.");
        return;
    }

    QSqlQuery check;
    check.prepare("SELECT COUNT(*) FROM studenti WHERE JMBG = :jmbg");
    check.bindValue(":jmbg", jmbg);
    if (!check.exec() || !check.next()) {
        QMessageBox::critical(this, "Greška pri provjeri", "Greška u upitu za provjeru: " + check.lastError().text());
        return;
    }

    if (check.value(0).toInt() > 0) {
        QMessageBox::warning(this, "Greška", "Student sa ovim JMBG već postoji.");
        return;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO studenti (JMBG, Ime, Prezime) VALUES (:jmbg, :ime, :prezime)");
    query.bindValue(":jmbg", jmbg);
    query.bindValue(":ime", ime);
    query.bindValue(":prezime", prezime);

    if (!query.exec()) {
        QMessageBox::critical(this, "Greška pri unosu", "Greška pri unosu u bazu: " + query.lastError().text());
        return;
    }

    QMessageBox::information(this, "Uspjeh", "Podaci su uspješno unijeti.");
}
void MainWindow::on_cancel_clicked()
{
    QApplication::quit();
}

void MainWindow::on_info_clicked()
{
    QString infoText =
        "OK dugme: Unosi ime, prezime i JMBG u bazu podataka.\n"
        "CANCEL dugme: Zatvara aplikaciju.\n"
        "Nacrtaj Gantov dijagram: Prikazuje Gantov dijagram na grafikama.";

    QMessageBox::information(this, "Opis dugmadi", infoText);
}

void MainWindow::on_gant_clicked()
{
    scene->clear();


    int trajanje1 = ui->proces1->value();
    int trajanje2 = ui->proces2->value();
    int trajanje3 = ui->proces3->value();

    QVector<int> trajanja = {trajanje1, trajanje2, trajanje3};

    int ukupnoTrajanje = trajanje1 + trajanje2 + trajanje3;
    int sirinaScene = ui->graphicsView->width();
    int visinaScene = ui->graphicsView->height();

    int brojProcesa = trajanja.size();
    int visinaBloka = visinaScene / brojProcesa;
    int xPozicija = 0;

    QVector<QColor> boje = {Qt::red, Qt::green, Qt::blue};

    for (int i = 0; i < brojProcesa; ++i) {
        int sirinaBloka = (trajanja[i] * sirinaScene) / ukupnoTrajanje;


        QGraphicsTextItem* text = scene->addText(QString("Proces %1").arg(i + 1));
        text->setPos(0, i * visinaBloka);


        QGraphicsRectItem* rect = scene->addRect(xPozicija, i * visinaBloka + 20, sirinaBloka, visinaBloka - 25);
        rect->setBrush(boje[i]);


        if (i > 0) {
            QGraphicsLineItem* line = scene->addLine(xPozicija, i * visinaBloka, xPozicija, i * visinaBloka + visinaBloka);
            QPen pen(Qt::DashLine);
            line->setPen(pen);
        }

        xPozicija += sirinaBloka;
    }
}
