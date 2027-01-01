#include "politsake.h"

#include "memopzkconverter.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QIcon>
#include <QMessageBox>

PolitSake::PolitSake()
{
    resize(1024, 740);
    setMinimumSize(1024, 740);

    setWindowIcon(QIcon(":/pics/favicon.ico"));
    setWindowTitle(tr("PolitSake"));

    auto reply = QMessageBox::question(this, tr("Disclaimer"),
                                       tr("9 апреля 2026 года Верховный Суд РФ принял решение о признании «Международного общественного движения „Мемориал“» экстремистской организацией.\n\nВыйти из этого приложения?"),
                                       QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        exit(1);
    }

    personsTab = new QWidget{this};
    prisonsTab = new QWidget{this};

    lineEditURL = new QLineEdit{personsTab};
    lineEditURL->setText(prisonersListURL);
    lineEditURL->setGeometry(10, 10, 415, 22);

    pushButtonWriteLetter = new QPushButton{personsTab};
    pushButtonWriteLetter->setIcon(QIcon(":/pics/couvert.bmp"));
    pushButtonWriteLetter->setGeometry(10, 35, 32, 32);
    pushButtonWriteLetter->setShortcut(QKeySequence{Qt::CTRL | Qt::Key_W});

    labelWriteLetter = new QLabel{personsTab};
    labelWriteLetter->setText(tr("⌘W"));
    labelWriteLetter->setGeometry(42, 35, 32, 32);

    lcdNumberLettersCount = new QLCDNumber{personsTab};
    lcdNumberLettersCount->display(0);
    lcdNumberLettersCount->setDigitCount(1 + 1 + 1);
    lcdNumberLettersCount->setGeometry(80, 35, 60, 32);

    pushButtonCopy = new QPushButton{personsTab};
    pushButtonCopy->setIcon(QIcon::fromTheme("edit-copy"));
    pushButtonCopy->setGeometry(145, 40, 22, 22);

    pushButtonBrowse = new QPushButton{personsTab};
    pushButtonBrowse->setText(tr("Browse"));
    pushButtonBrowse->setGeometry(170, 40, 60, 22);

    pushButtonSearch = new QPushButton{personsTab};
    pushButtonSearch->setText(tr("Search"));
    pushButtonSearch->setGeometry(235, 40, 60, 22);

    lineEditFilter = new QLineEdit{personsTab};
    // To be enabled as soon as prisonersListView has been enabled
    lineEditFilter->setEnabled(false);
    lineEditFilter->setGeometry(300, 40, 125, 22);
    lineEditFilter->setPlaceholderText(tr("Filter by name"));
    lineEditFilter->setClearButtonEnabled(true);

    prisonersListView = new QListView{personsTab};
    // To be enabled as soon as prisonersListModel has been populated
    prisonersListView->setEnabled(false);
    prisonersListView->setGeometry(10, 75, 415, 635);

    prisonersListModel = nullptr;
    QMetaObject::invokeMethod(this, &PolitSake::generatePrisonersListModel, Qt::QueuedConnection);

    prisonersListProxyModel = new QSortFilterProxyModel{this};
    prisonersListProxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    prisonersListProxyModel->setFilterKeyColumn(0);

#ifdef QT_WEBENGINEWIDGETS_LIB
    webEngineView = new QWebEngineView {this};
    webEngineView->setGeometry(445, 75, 579, 640);

    webEngineView->load(MemoPZKConverter::getLoadingPage());
    webEngineView->show();
#endif

    setTabOrder(lineEditURL, pushButtonWriteLetter);
    setTabOrder(pushButtonWriteLetter, prisonersListView);
    setTabOrder(prisonersListView, pushButtonCopy);
    setTabOrder(pushButtonCopy, pushButtonBrowse);
    setTabOrder(pushButtonBrowse, pushButtonSearch);
    setTabOrder(pushButtonSearch, lineEditFilter);

    addTab(personsTab, tr("&Persons"));

    labelFacilityAddress = new QLabel{prisonsTab};
    labelFacilityAddress->setGeometry(10, 0, 780, 80);

    penitentiaryDatabase = new PenitentiaryDatabase{prisonsTab};
    penitentiaryDatabase->setGeometry(10, 75, 350, 635);

    addTab(prisonsTab, tr("&Facilities"));

    connect(pushButtonCopy, &QPushButton::clicked, this, &PolitSake::copyPrisonerInformation);

    connect(pushButtonBrowse, &QPushButton::clicked, this, &PolitSake::browsePrisoner);

    connect(pushButtonSearch, &QPushButton::clicked, this, &PolitSake::searchPrisoner);

    connect(pushButtonWriteLetter, &QPushButton::clicked, this, &PolitSake::writeLetter);

    connect(lineEditFilter, &QLineEdit::textChanged, [=](const QString &s) {
        prisonersListView->clearSelection();

        // Apply the string filter
        prisonersListProxyModel->setFilterFixedString(s.trimmed());

        // Invalidate currentPrisonerIndex
        currentPrisonerIndex = QModelIndex{};
    });

    connect(penitentiaryDatabase->selectionModel(), &QItemSelectionModel::currentChanged, this,
            &PolitSake::updateCurrentFacility);
}

void PolitSake::browsePrisoner()
{
    if (!currentPrisonerIndex.isValid()) {
        QMessageBox::information(this, tr("Information"), tr("Prisoner not clicked"));
        return;
    }

    QString currentPrisoner = currentPrisonerIndex.data().toString();
    QDesktopServices::openUrl(MemoPZKConverter::convertToURL(currentPrisoner));
}

void PolitSake::copyPrisonerInformation()
{
    if (!currentPrisonerIndex.isValid()) {
        QMessageBox::information(this, tr("Information"), tr("Prisoner not clicked"));
        return;
    }

    QString currentPrisoner = currentPrisonerIndex.data().toString();
    QGuiApplication::clipboard()->setText(currentPrisoner);
}

void PolitSake::searchPrisoner()
{
    if (!currentPrisonerIndex.isValid()) {
        QMessageBox::information(this, tr("Information"), tr("Prisoner not clicked"));
        return;
    }

    QString currentPrisoner = currentPrisonerIndex.data().toString();
    QDesktopServices::openUrl(MemoPZKConverter::convertToSearchURL(currentPrisoner));
}

namespace {

#ifdef QT_WEBENGINEWIDGETS_LIB
QString getFacilitySearchURL(QString facilityName)
{
    // Displays the F-Atlas results at the top
    QString result = "https://www.google.com/search?q=-ai+site%3Af-atlas.ru+";
    result += facilityName;
    return result;
}
#endif

} // namespace

void PolitSake::updateCurrentFacility(QModelIndex modelIndex)
{
    QString facilityName = modelIndex.data().toString();

    PenitentiaryDatabase::Address facilityAddress = penitentiaryDatabase->getAddressForPenitentiary(
                                                        facilityName);

    QString facilityAddressText = facilityName;
    if (!facilityAddress.zip.isEmpty()) {
        facilityAddressText += QString{"\n%1\n%2 %3"}.arg(facilityAddress.location)
                               .arg(facilityAddress.zip)
                               .arg(facilityAddress.state);
    }

    labelFacilityAddress->setText(facilityAddressText);

#ifdef QT_WEBENGINEWIDGETS_LIB
    webEngineView->load(getFacilitySearchURL(facilityName));
    webEngineView->show();
#endif
}

void PolitSake::updateCurrentPrisoner(QModelIndex modelIndex)
{
    currentPrisonerIndex = modelIndex;

#ifdef QT_WEBENGINEWIDGETS_LIB
    QString currentPrisoner = currentPrisonerIndex.data().toString();
    webEngineView->load(MemoPZKConverter::convertToURL(currentPrisoner));
    webEngineView->show();
#endif
}

void PolitSake::updateLettersCount()
{
    lcdNumberLettersCount->display(prisonersListModel->getCheckedItemsNumber());
}

void PolitSake::writeLetter()
{
    if (!currentPrisonerIndex.isValid()) {
        QMessageBox::information(this, tr("Information"), tr("Prisoner not clicked"));
        return;
    }

    prisonersListView->model()->setData(currentPrisonerIndex, Qt::Checked, Qt::CheckStateRole);

    QString currentPrisoner = currentPrisonerIndex.data().toString();
    auto facilityNameIndex = prisonersToFacilities.find(currentPrisoner);

    QString facilityName;
    if (facilityNameIndex != prisonersToFacilities.end()) {
        facilityName = *facilityNameIndex;
    }

    // TODO: Get rid of the birth year in the facility name for some databases
    if (facilityName.endsWith("г. р.")) {
        facilityName.chop(facilityName.length() - facilityName.lastIndexOf(','));
    }

    auto birthYearIndex = prisonersToYears.find(currentPrisoner);
    QString birthYear;
    if (birthYearIndex != prisonersToYears.end()) {
        birthYear = *birthYearIndex;
    }

    PenitentiaryDatabase::Address facilityAddress = penitentiaryDatabase->getAddressForPenitentiary(
                                                        facilityName);

    QString letterAddressText = birthYear.isEmpty() ? QString{"%1\n%2"}.arg(currentPrisoner).arg(
                                    facilityName) : QString{"%1 (%2)\n%3"}.arg(currentPrisoner).arg(birthYear).arg(facilityName);
    if (!facilityAddress.zip.isEmpty()) {
        letterAddressText += QString{"\n%1\n%2 %3"}.arg(facilityAddress.location).arg(
                                 facilityAddress.zip).arg(facilityAddress.state);
    }

    QMessageBox::information(this, tr("Information"), letterAddressText);

    prisonersListView->setFocus();
}

void PolitSake::generatePrisonersListModel()
{
    prisonersListModel = new PrisonersListModel{personsTab, prisonersListView, prisonersToFacilities, prisonersToYears};

    if (prisonersListModel->getTotalItemsNumber() == 0) {
        // Should this be an error?
        QMessageBox::critical(this, tr("Error"), tr("Prisoners list is unavailable"));
        return;
    }

    prisonersListProxyModel->setSourceModel(prisonersListModel);
    prisonersListView->setModel(prisonersListProxyModel);

    connect(prisonersListModel, &QStringListModel::dataChanged, this, &PolitSake::updateLettersCount);
    connect(prisonersListView->selectionModel(), &QItemSelectionModel::currentChanged, this,
            &PolitSake::updateCurrentPrisoner);

    prisonersListView->setEnabled(true);
    lineEditFilter->setEnabled(true);
}
