// NEXUSWAVE-NODE-RDS - names of the days and short names of the months in the station languages of the European Latin
// alphabet, in capitals and only with characters of the RDS table.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#pragma once

#include <array>
#include <string>

namespace nexuswave {

struct RdsDayNames {
    const char* code;
    std::array<const char*, 7> days;    // from Monday
    std::array<const char*, 7> brief;   // the short forms of the days
    std::array<const char*, 12> months;  // short forms, from January
};

inline constexpr RdsDayNames kRdsDayNames[] = {
    {"en",
     {"MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY", "SUNDAY"},
     {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"},
     {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"}},
    {"es",
     {"LUNES", "MARTES", "MIÉRCOLES", "JUEVES", "VIERNES", "SÁBADO", "DOMINGO"},
     {"LUN", "MAR", "MIÉ", "JUE", "VIE", "SÁB", "DOM"},
     {"ENE", "FEB", "MAR", "ABR", "MAY", "JUN", "JUL", "AGO", "SEPT", "OCT", "NOV", "DIC"}},
    {"de",
     {"MONTAG", "DIENSTAG", "MITTWOCH", "DONNERSTAG", "FREITAG", "SAMSTAG", "SONNTAG"},
     {"MO", "DI", "MI", "DO", "FR", "SA", "SO"},
     {"JAN", "FEB", "MÄR", "APR", "MAI", "JUN", "JUL", "AUG", "SEP", "OKT", "NOV", "DEZ"}},
    {"fr",
     {"LUNDI", "MARDI", "MERCREDI", "JEUDI", "VENDREDI", "SAMEDI", "DIMANCHE"},
     {"LUN", "MAR", "MER", "JEU", "VEN", "SAM", "DIM"},
     {"JANV", "FÉVR", "MARS", "AVR", "MAI", "JUIN", "JUIL", "AOÛT", "SEPT", "OCT", "NOV", "DÉC"}},
    {"it",
     {"LUNEDÌ", "MARTEDÌ", "MERCOLEDÌ", "GIOVEDÌ", "VENERDÌ", "SABATO", "DOMENICA"},
     {"LUN", "MAR", "MER", "GIO", "VEN", "SAB", "DOM"},
     {"GEN", "FEB", "MAR", "APR", "MAG", "GIU", "LUG", "AGO", "SET", "OTT", "NOV", "DIC"}},
    {"pt-PT",
     {"SEGUNDA-FEIRA", "TERÇA-FEIRA", "QUARTA-FEIRA", "QUINTA-FEIRA", "SEXTA-FEIRA", "SÁBADO", "DOMINGO"},
     {"SEGUNDA", "TERÇA", "QUARTA", "QUINTA", "SEXTA", "SÁBADO", "DOMINGO"},
     {"JAN", "FEV", "MAR", "ABR", "MAI", "JUN", "JUL", "AGO", "SET", "OUT", "NOV", "DEZ"}},
    {"ca",
     {"DILLUNS", "DIMARTS", "DIMECRES", "DIJOUS", "DIVENDRES", "DISSABTE", "DIUMENGE"},
     {"DL", "DT", "DC", "DJ", "DV", "DS", "DG"},
     {"GEN", "FEBR", "MARÇ", "ABR", "MAIG", "JUNY", "JUL", "AG", "SET", "OCT", "NOV", "DES"}},
    {"eu",
     {"ASTELEHENA", "ASTEARTEA", "ASTEAZKENA", "OSTEGUNA", "OSTIRALA", "LARUNBATA", "IGANDEA"},
     {"AL", "AR", "AZ", "OG", "OR", "LR", "IG"},
     {"URT", "OTS", "MAR", "API", "MAI", "EKA", "UZT", "ABU", "IRA", "URR", "AZA", "ABE"}},
    {"gl",
     {"LUNS", "MARTES", "MÉRCORES", "XOVES", "VENRES", "SÁBADO", "DOMINGO"},
     {"LUNS", "MAR", "MÉR", "XOV", "VEN", "SÁB", "DOM"},
     {"XAN", "FEB", "MAR", "ABR", "MAIO", "XUÑO", "XUL", "AGO", "SET", "OUT", "NOV", "DEC"}},
    {"nl",
     {"MAANDAG", "DINSDAG", "WOENSDAG", "DONDERDAG", "VRIJDAG", "ZATERDAG", "ZONDAG"},
     {"MA", "DI", "WO", "DO", "VR", "ZA", "ZO"},
     {"JAN", "FEB", "MRT", "APR", "MEI", "JUN", "JUL", "AUG", "SEP", "OKT", "NOV", "DEC"}},
    {"da",
     {"MANDAG", "TIRSDAG", "ONSDAG", "TORSDAG", "FREDAG", "LØRDAG", "SØNDAG"},
     {"MAN", "TIRS", "ONS", "TORS", "FRE", "LØR", "SØN"},
     {"JAN", "FEB", "MAR", "APR", "MAJ", "JUN", "JUL", "AUG", "SEP", "OKT", "NOV", "DEC"}},
    {"sv",
     {"MÅNDAG", "TISDAG", "ONSDAG", "TORSDAG", "FREDAG", "LÖRDAG", "SÖNDAG"},
     {"MÅN", "TIS", "ONS", "TORS", "FRE", "LÖR", "SÖN"},
     {"JAN", "FEB", "MARS", "APR", "MAJ", "JUNI", "JULI", "AUG", "SEP", "OKT", "NOV", "DEC"}},
    {"nb",
     {"MANDAG", "TIRSDAG", "ONSDAG", "TORSDAG", "FREDAG", "LØRDAG", "SØNDAG"},
     {"MAN", "TIR", "ONS", "TOR", "FRE", "LØR", "SØN"},
     {"JAN", "FEB", "MAR", "APR", "MAI", "JUN", "JUL", "AUG", "SEP", "OKT", "NOV", "DES"}},
    {"fi",
     {"MAANANTAI", "TIISTAI", "KESKIVIIKKO", "TORSTAI", "PERJANTAI", "LAUANTAI", "SUNNUNTAI"},
     {"MA", "TI", "KE", "TO", "PE", "LA", "SU"},
     {"TAMMI", "HELMI", "MAALIS", "HUHTI", "TOUKO", "KESÄ", "HEINÄ", "ELO", "SYYS", "LOKA", "MARRAS", "JOULU"}},
    {"et",
     {"ESMASPÄEV", "TEISIPÄEV", "KOLMAPÄEV", "NELJAPÄEV", "REEDE", "LAUPÄEV", "PÜHAPÄEV"},
     {"E", "T", "K", "N", "R", "L", "P"},
     {"JAAN", "VEEBR", "MÄRTS", "APR", "MAI", "JUUNI", "JUULI", "AUG", "SEPT", "OKT", "NOV", "DETS"}},
    {"lv",
     {"PIRMDIENA", "OTRDIENA", "TREŠDIENA", "CETURTDIENA", "PIEKTDIENA", "SESTDIENA", "SVETDIENA"},
     {"PIRMD", "OTRD", "TREŠD", "CETURTD", "PIEKTD", "SESTD", "SVETD"},
     {"JANV", "FEBR", "MARTS", "APR", "MAIJS", "JUN", "JUL", "AUG", "SEPT", "OKT", "NOV", "DEC"}},
    {"lt",
     {"PIRMADIENIS", "ANTRADIENIS", "TREČIADIENIS", "KETVIRTADIENIS", "PENKTADIENIS", "ŠEŠTADIENIS", "SEKMADIENIS"},
     {"PR", "AN", "TR", "KT", "PN", "ŠT", "SK"},
     {"01", "02", "03", "04", "05", "06", "07", "08", "09", "10", "11", "12"}},
    {"pl",
     {"PONIEDZIALEK", "WTOREK", "ŚRODA", "CZWARTEK", "PIATEK", "SOBOTA", "NIEDZIELA"},
     {"PON", "WT", "ŚR", "CZW", "PT", "SOB", "NIEDZ"},
     {"STY", "LUT", "MAR", "KWI", "MAJ", "CZE", "LIP", "SIE", "WRZ", "PAŹ", "LIS", "GRU"}},
    {"cs",
     {"PONDELÍ", "ÚTERÝ", "STŘEDA", "ČTVRTEK", "PÁTEK", "SOBOTA", "NEDELE"},
     {"PO", "ÚT", "ST", "ČT", "PÁ", "SO", "NE"},
     {"LED", "ÚNO", "BŘE", "DUB", "KVE", "ČVN", "ČVC", "SRP", "ZÁŘ", "ŘÍJ", "LIS", "PRO"}},
    {"sk",
     {"PONDELOK", "UTOROK", "STREDA", "ŠTVRTOK", "PIATOK", "SOBOTA", "NEDELA"},
     {"PO", "UT", "ST", "ŠT", "PI", "SO", "NE"},
     {"JAN", "FEB", "MAR", "APR", "MÁJ", "JÚN", "JÚL", "AUG", "SEP", "OKT", "NOV", "DEC"}},
    {"sl",
     {"PONEDELJEK", "TOREK", "SREDA", "ČETRTEK", "PETEK", "SOBOTA", "NEDELJA"},
     {"PON", "TOR", "SRE", "ČET", "PET", "SOB", "NED"},
     {"JAN", "FEB", "MAR", "APR", "MAJ", "JUN", "JUL", "AVG", "SEP", "OKT", "NOV", "DEC"}},
    {"hr",
     {"PONEDJELJAK", "UTORAK", "SRIJEDA", "ČETVRTAK", "PETAK", "SUBOTA", "NEDJELJA"},
     {"PON", "UTO", "SRI", "ČET", "PET", "SUB", "NED"},
     {"SIJ", "VELJ", "OŽU", "TRA", "SVI", "LIP", "SRP", "KOL", "RUJ", "LIS", "STU", "PRO"}},
    {"hu",
     {"HÉTFO", "KEDD", "SZERDA", "CSÜTÖRTÖK", "PÉNTEK", "SZOMBAT", "VASÁRNAP"},
     {"H", "K", "SZE", "CS", "P", "SZO", "V"},
     {"JAN", "FEBR", "MÁRC", "ÁPR", "MÁJ", "JÚN", "JÚL", "AUG", "SZEPT", "OKT", "NOV", "DEC"}},
    {"ro",
     {"LUNI", "MARTI", "MIERCURI", "JOI", "VINERI", "SÂMBATA", "DUMINICA"},
     {"LUN", "MAR", "MIE", "JOI", "VIN", "SÂM", "DUM"},
     {"IAN", "FEB", "MAR", "APR", "MAI", "IUN", "IUL", "AUG", "SEPT", "OCT", "NOV", "DEC"}},
};

// The names of a language; English for a code that is not here.
inline const RdsDayNames& rds_day_names(const std::string& code) {
    for (const RdsDayNames& one : kRdsDayNames) {
        if (code == one.code) return one;
    }
    return kRdsDayNames[0];
}

inline bool rds_day_language(const std::string& code) { return code == rds_day_names(code).code; }

}  // namespace nexuswave
