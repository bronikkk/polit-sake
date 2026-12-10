#include "prisonerslistmodel.h"

#include "politsake.h"

#include <QColor>
#include <QCursor>
#include <QEventLoop>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QRegularExpression>

namespace {

static constexpr auto arrestLocationField =
    "Текущее место меры пресечения";

static constexpr auto birthYearAbbreviationField = "ГР";

static constexpr auto birthYearField = "Год рождения";

static constexpr auto initialsField = "ФИО";

static constexpr auto letterAddressField = "Адрес для писем";

static constexpr auto prisonLocationField =
    "Текущее место отбывания наказания";

bool isAnonymous(QString name)
{
    return name.startsWith("N (") || name.startsWith("Неизвестное лицо")
           || name == "Пожелал остаться анонимным" || name.contains('.');
}

QString appendToPrisonersList(QStringList &prisonersList, const QString &recordsOffset,
                              QSet<QString> &uniquePrisoners, QMap<QString, QString> &prisonersToFacilities,
                              QMap<QString, QString> &prisonersToYears)
{
    static QRegularExpression badQuotationMarks{"»«.*"};

    QString fullURL = PolitSake::prisonersListURL;
    if (!recordsOffset.isEmpty()) {
        fullURL += "?offset=" + recordsOffset;
    }

    QNetworkRequest networkRequest{QUrl{fullURL}};

    // Fill common headers
    QByteArray bearerToken = QString{PolitSake::airTableToken}.toLatin1();
    networkRequest.setRawHeader("Authorization", "Bearer " + bearerToken);

    QNetworkAccessManager networkAccessManager;
    QNetworkReply *reply = networkAccessManager.get(networkRequest);

    QEventLoop loop;
    QObject::connect(reply, SIGNAL(finished()), &loop, SLOT(quit()));
    loop.exec();

    if (reply->error()) {
        return {};
    }

    QJsonDocument document = QJsonDocument::fromJson(reply->readAll());

    QJsonObject prisonersObject = document.object();

    auto prisonersRecords = prisonersObject["records"];

    if (!prisonersRecords.isArray()) {
        return {};
    }

    const auto prisonersArray = prisonersRecords.toArray();

    for (const auto &prisoner : prisonersArray) {
        auto prisonerFields = prisoner[QString("fields")];

        auto letterAddress = prisonerFields[prisonLocationField];

        QString letterAddressString;
        if (!letterAddress.isString() || (letterAddressString = letterAddress.toString()).isEmpty()) {
            letterAddress = prisonerFields[arrestLocationField];
        }

        if (!letterAddress.isString() || (letterAddressString = letterAddress.toString()).isEmpty()) {
            letterAddress = prisonerFields[letterAddressField];

            if (!letterAddress.isString()) {
                continue;
            }

            letterAddressString = letterAddress.toString();
            if (letterAddressString.isEmpty() || letterAddressString == "Неизвестно"
                    || letterAddressString == "неизвестно") {
                continue;
            }
        }

        auto initials = prisonerFields[initialsField];

        if (!initials.isString()) {
            continue;
        }

        QString initialsString = initials.toString();

        if (isAnonymous(initialsString)) {
            continue;
        }

        if (uniquePrisoners.contains(initialsString)) {
            continue;
        }

        letterAddressString = letterAddressString.split('\n').first();

        if (letterAddressString.startsWith(",")) {
            letterAddressString.remove(0, 1);
        }

        letterAddressString = letterAddressString.trimmed();

        if (letterAddressString.startsWith("\"")) {
            letterAddressString.remove(0, 1);
        }

        int verticalBarIndex = letterAddressString.indexOf("| ФКУ");
        if (-1 != verticalBarIndex) {
            letterAddressString = letterAddressString.remove(0, verticalBarIndex + 1);
        }

        letterAddressString = letterAddressString.trimmed();

        if (letterAddressString.endsWith("\"")) {
            letterAddressString.chop(1);
        }

        if (letterAddressString.endsWith(",")) {
            letterAddressString.chop(1);
        }

        verticalBarIndex = letterAddressString.lastIndexOf(" |");
        if (-1 != verticalBarIndex) {
            letterAddressString = letterAddressString.remove(verticalBarIndex,
                                                             letterAddressString.length() - verticalBarIndex);
        }

        letterAddressString = letterAddressString.trimmed();

        letterAddressString.replace("(\"\"", "(«");
        letterAddressString.replace("\"\")", "»)");

        letterAddressString.replace("\u00A0", " ");

        letterAddressString.replace(badQuotationMarks, "»");

        uniquePrisoners.insert(initialsString);
        prisonersList.append(initialsString);

        prisonersToFacilities[initialsString] = letterAddressString;

        auto prisonerBirthYear = prisonerFields[birthYearField];

        QString prisonerBirthYearString;
        if (!prisonerBirthYear.isString()
                || (prisonerBirthYearString = prisonerBirthYear.toString()).isEmpty()) {
            auto prisonerBirthYearNumber = prisonerFields[birthYearAbbreviationField].toInt();
            if (prisonerBirthYearNumber > 0) {
                prisonerBirthYearString = QString::number(prisonerBirthYearNumber);
            }
        }

        prisonersToYears[initialsString] = prisonerBirthYearString;
    }

    auto offsetObject = prisonersObject["offset"];
    if (!offsetObject.isString()) {
        return {};
    }

    return offsetObject.toString();
}

}

PrisonersListModel::PrisonersListModel(QWidget *parent,
                                       QListView *listView,
                                       QMap<QString, QString> &prisonersToFacilities,
                                       QMap<QString, QString> &prisonersToYears) : QStringListModel{parent}
{
    listView->setModel(this);

    QStringList prisonersList;
    QSet<QString> uniquePrisoners;

    QString recordsOffset;

    static QCursor waitCursor{Qt::CursorShape::WaitCursor};

    parent->setCursor(waitCursor);

    do {
        recordsOffset = appendToPrisonersList(prisonersList, recordsOffset, uniquePrisoners,
                                              prisonersToFacilities, prisonersToYears);

        prisonersList.sort();
        setStringList(prisonersList);
    } while (!recordsOffset.isEmpty());

    totalItemsNumber = prisonersList.size();

    parent->unsetCursor();

    listView->setEnabled(true);
}

int PrisonersListModel::getCheckedItemsNumber() const
{
    return static_cast<int>(checkedItems.size());
}

int PrisonersListModel::getTotalItemsNumber() const
{
    return totalItemsNumber;
}

Qt::ItemFlags PrisonersListModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags defaultFlags = QStringListModel::flags(index);
    if (index.isValid()) {
        return defaultFlags | Qt::ItemIsUserCheckable;
    }
    return defaultFlags;
}

QVariant PrisonersListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return QVariant{};
    }

    if (role == Qt::CheckStateRole) {
        return checkedItems.contains(index) ? Qt::Checked : Qt::Unchecked;
    } else if (role == Qt::BackgroundRole) {
        return checkedItems.contains(index) ? QColor{colorChecked} :
               QColor{colorUnchecked};
    }

    return QStringListModel::data(index, role);
}

bool PrisonersListModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || role != Qt::CheckStateRole) {
        return false;
    }

    if (value == Qt::Checked) {
        checkedItems.insert(index);
    } else {
        checkedItems.remove(index);
    }

    emit dataChanged(index, index);
    return true;
}
