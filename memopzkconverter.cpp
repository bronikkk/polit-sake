#include "memopzkconverter.h"

#include <QMap>

QString MemoPZKConverter::convertToSearchURL(QString prisonerName)
{
    QString result = "https://memopzk.org/search/?q=";

    for (auto character : prisonerName) {
        if (character == '(' || character == ')' || (character >= 'A' && character <= 'Z')
                || (character >= 'a' && character <= 'z')) {
            continue;
        }

        if (character == ' ') {
            result += '+';
            continue;
        }

        result += character;
    }

    if (result.endsWith("+")) {
        result.chop(1);
    }

    return result;
}

QString MemoPZKConverter::convertToURL(QString prisonerName)
{
    static QMap<QChar, QString> transliterationMap{
        {QChar{0x0020}, "-"},   // <whitespace>
        {QChar{0x0410}, "a"},   // A
        {QChar{0x0411}, "b"},   // Be
        {QChar{0x0412}, "v"},   // Ve
        {QChar{0x0413}, "g"},   // Ghe
        {QChar{0x0414}, "d"},   // De
        {QChar{0x0415}, "e"},   // Ye
        {QChar{0x0401}, "yo"},  // Yo
        {QChar{0x0416}, "zh"},  // ZHe
        {QChar{0x0417}, "z"},   // Ze
        {QChar{0x0418}, "i"},   // I
        {QChar{0x0419}, "j"},   // I kratkoye
        {QChar{0x041A}, "k"},   // Ka
        {QChar{0x041B}, "l"},   // eL
        {QChar{0x041C}, "m"},   // eM
        {QChar{0x041D}, "n"},   // eN
        {QChar{0x041E}, "o"},   // O
        {QChar{0x041F}, "p"},   // Pe
        {QChar{0x0420}, "r"},   // eR
        {QChar{0x0421}, "s"},   // eS
        {QChar{0x0422}, "t"},   // Тe
        {QChar{0x0423}, "u"},   // U
        {QChar{0x0424}, "f"},   // eF
        {QChar{0x0425}, "h"},   // KHa
        {QChar{0x0426}, "cz"},  // TSe
        {QChar{0x0427}, "ch"},  // CHe
        {QChar{0x0428}, "sh"},  // SHa
        {QChar{0x0429}, "shh"}, // SHCHa
        {QChar{0x042A}, ""},    //
        {QChar{0x042B}, "y"},   // Y
        {QChar{0x042C}, ""},    //
        {QChar{0x042D}, "e"},   // E
        {QChar{0x042E}, "yu"},  // YU
        {QChar{0x042F}, "ya"},  // YA
        {QChar{0x0430}, "a"},   // a
        {QChar{0x0431}, "b"},   // be
        {QChar{0x0432}, "v"},   // ve
        {QChar{0x0433}, "g"},   // ghe
        {QChar{0x0434}, "d"},   // de
        {QChar{0x0435}, "e"},   // ye
        {QChar{0x0451}, "yo"},  // yo
        {QChar{0x0436}, "zh"},  // zhe
        {QChar{0x0437}, "z"},   // ze
        {QChar{0x0438}, "i"},   // i
        {QChar{0x0439}, "j"},   // i kratkoye
        {QChar{0x043A}, "k"},   // ka
        {QChar{0x043B}, "l"},   // el
        {QChar{0x043C}, "m"},   // em
        {QChar{0x043D}, "n"},   // en
        {QChar{0x043E}, "o"},   // o
        {QChar{0x043F}, "p"},   // pe
        {QChar{0x0440}, "r"},   // er
        {QChar{0x0441}, "s"},   // es
        {QChar{0x0442}, "t"},   // te
        {QChar{0x0443}, "u"},   // u
        {QChar{0x0444}, "f"},   // ef
        {QChar{0x0445}, "h"},   // kha
        {QChar{0x0446}, "cz"},  // tse
        {QChar{0x0447}, "ch"},  // che
        {QChar{0x0448}, "sh"},  // sha
        {QChar{0x0449}, "shh"}, // shcha
        {QChar{0x044A}, ""},    //
        {QChar{0x044B}, "y"},   // y
        {QChar{0x044C}, ""},    //
        {QChar{0x044D}, "e"},   // e
        {QChar{0x044E}, "yu"},  // yu
        {QChar{0x044F}, "ya"}   // ya
    };

    QString result = "https://memopzk.org/figurant/";

    for (auto character : prisonerName) {
        if (character == '(') {
            break;
        }

        result += transliterationMap[character];
    }

    if (result.endsWith("-")) {
        result.chop(1);
    }

    return result;
}

QString MemoPZKConverter::getLoadingPage()
{
    return "https://memopzk.org/donate/";
}
