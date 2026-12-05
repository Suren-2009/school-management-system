#include <cctype>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include <mysql/mysql.h>
#include "CourseCatalog.h"

struct Student {
    std::string studentId;
    std::string firstName;
    std::string surname;
    std::string address;
    std::string gender;
    std::string dob;
    std::string mobile;
    std::string email;
    std::string guardianFirstName;
    std::string guardianSurname;
    std::string guardianAddress;
    std::string guardianMobile;
    std::string guardianEmail;
    std::string courseName;
    std::string courseCode;
    std::string faculty;
    std::string dean;
    std::string courseLeader;
};

namespace Config {
    const char* HOST = "127.0.0.1";
    const char* USER = "root";
    const char* PASS = "YourNewPassword";
    const char* DB   = "sms";
    const unsigned int PORT = 3306;
}

void clearInputBuffer() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

static std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string promptLine(const std::string& label, bool allowEmpty = true) {
    std::string value;
    while (true) {
        std::cout << label;
        std::getline(std::cin, value);
        if (!value.empty() || allowEmpty) {
            return value;
        }
        std::cout << "Դաշտը չի կարող դատարկ լինել։ Կրկին մուտքագրեք։\n";
    }
}

MYSQL* connectDatabase() {
    MYSQL* conn = mysql_init(nullptr);
    if (!conn) {
        std::cerr << "MySQL-ի սկզբնավորման սխալ։\n";
        return nullptr;
    }

    mysql_options(conn, MYSQL_SET_CHARSET_NAME, "utf8mb4");

    if (!mysql_real_connect(conn, Config::HOST, Config::USER, Config::PASS, Config::DB, Config::PORT, nullptr, 0)) {
        std::cerr << "Տվյալների բազային միանալու սխալ. " << mysql_error(conn) << "\n";
        mysql_close(conn);
        return nullptr;
    }
    return conn;
}

std::string escapeSql(MYSQL* conn, const std::string& input) {
    std::string escaped(input.size() * 2 + 1, '\0');
    unsigned long len = mysql_real_escape_string(conn, &escaped[0], input.c_str(), input.size());
    escaped.resize(len);
    return escaped;
}

void showAllStudents(MYSQL* conn) {
    const char* query =
        "SELECT student_id, first_name, surname, gender, dob, mobile, course_name, course_code, faculty, dean "
        "FROM students ORDER BY CAST(student_id AS UNSIGNED), id ASC";

    if (mysql_query(conn, query) != 0) {
        std::cerr << "Գրառումները կարդալու սխալ. " << mysql_error(conn) << "\n";
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        std::cerr << "Արդյունքը ստանալու սխալ։\n";
        return;
    }

    std::cout << "\n=== ՈՒՍԱՆՈՂՆԵՐԻ ՑԱՆԿ (sms ԲԱԶԱ) ===\n";
    MYSQL_ROW row;
    int count = 0;
    while ((row = mysql_fetch_row(res))) {
        ++count;
        std::cout << "ID: " << (row[0] ? row[0] : "") << " | "
                  << (row[1] ? row[1] : "") << " " << (row[2] ? row[2] : "")
                  << " | Սեռ. " << (row[3] ? row[3] : "")
                  << " | Ծննդ. " << (row[4] ? row[4] : "")
                  << " | Հեռ. " << (row[5] ? row[5] : "") << "\n"
                  << "    Առարկա. " << (row[6] ? row[6] : "")
                  << " (" << (row[7] ? row[7] : "") << ") | Կուրս. "
                  << (row[8] ? row[8] : "") << " | "
                  << (row[9] ? row[9] : "") << "\n";
    }
    if (count == 0) {
        std::cout << "Գրառումներ դեռ չկան։\n";
    }
    std::cout << "=====================================\n\n";
    mysql_free_result(res);
}

void selectCourse(Student& s) {
    auto courses = getCourseCatalog();
    std::cout << "\nԸնտրեք առարկան և կուրսը.\n";
    for (size_t i = 0; i < courses.size(); ++i) {
        std::cout << (i + 1) << ". " << courses[i].name
                  << " (" << courses[i].code << ") — Կուրս. " << courses[i].faculty << "\n";
    }
    std::cout << "0. Մաքրել առարկայի և կուրսի տվյալները\n";

    int choice = -1;
    while (true) {
        std::cout << "Համարը. ";
        if (std::cin >> choice && choice >= 0 && static_cast<size_t>(choice) <= courses.size()) {
            clearInputBuffer();
            break;
        }
        std::cout << "Սխալ ընտրություն։ Մուտքագրեք թիվ 0-ից մինչև " << courses.size() << "։\n";
        clearInputBuffer();
    }

    if (choice == 0) {
        s.courseName.clear();
        s.courseCode.clear();
        s.faculty.clear();
        s.dean.clear();
        s.courseLeader.clear();
        std::cout << "Առարկայի և կուրսի տվյալները մաքրվեցին։\n";
        return;
    }

    const CourseInfo& selected = courses[choice - 1];
    s.courseName = selected.name;
    s.courseCode = selected.code;
    s.faculty = selected.faculty;
    s.dean = selected.dean;
    s.courseLeader = selected.leader;

    std::cout << "Ինքնալրացվեց -> Կոդ. " << s.courseCode
              << " | Կուրս. " << s.faculty
              << " | Քոլեջ. " << s.dean
              << " | Ղեկավար. " << s.courseLeader << "\n";
}

void addStudentFlow(MYSQL* conn) {
    while (true) {
        Student s;
        std::cout << "\n--- ՆՈՐ ՈՒՍԱՆՈՂԻ ՏՎՅԱԼՆԵՐԻ ՄՈՒՏՔԱԳՐՈՒՄ ---\n";
        s.studentId         = trim(promptLine("Ուսանողի ID (օր.՝ 9): ", false));
        s.firstName         = trim(promptLine("Անուն (օր.՝ Արամ). ", false));
        s.surname           = trim(promptLine("Ազգանուն (օր.՝ Սարգսյան). ", false));
        s.address           = trim(promptLine("Ուսանողի հասցեն. "));
        s.gender            = trim(promptLine("Սեռը (Արական / Իգական). "));
        s.dob               = trim(promptLine("Ծննդյան ամսաթիվը (ՏՏՏՏ-ԱՄ-ՕՐ, օր.՝ 2008-05-14). "));
        s.mobile            = trim(promptLine("Ուսանողի հեռախոսահամարը. "));
        s.email             = trim(promptLine("Ուսանողի էլ. փոստը. "));

        std::cout << "--- ԽՆԱՄԱԿԱԼԻ / ԾՆՈՂԻ ՏՎՅԱԼՆԵՐԸ ---\n";
        s.guardianFirstName = trim(promptLine("Խնամակալի անունը. "));
        s.guardianSurname   = trim(promptLine("Խնամակալի ազգանունը. "));
        s.guardianAddress   = trim(promptLine("Խնամակալի հասցեն. "));
        s.guardianMobile    = trim(promptLine("Խնամակալի հեռախոսահամարը. "));
        s.guardianEmail     = trim(promptLine("Խնամակալի էլ. փոստը. "));

        std::cout << "--- ԱՌԱՐԿԱ ԵՎ ԿՈՒՐՍ ---\n";
        selectCourse(s);

        std::cout << "\nԳործողություններ.\n"
                  << "1. Պահպանել MySQL բազայում\n"
                  << "2. Մաքրել դաշտերը և սկսել նորից\n"
                  << "0. Չեղարկել և վերադառնալ մենյու\n"
                  << "Ընտրություն. ";

        int action = -1;
        if (!(std::cin >> action)) {
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        if (action == 2) {
            std::cout << "Դաշտերը զրոյացվեցին։ Սկսում ենք նորից։\n";
            continue;
        }
        if (action == 0) {
            std::cout << "Ավելացումը չեղարկվեց։\n\n";
            return;
        }
        if (action != 1) {
            continue;
        }

        std::string dobSql = s.dob.empty() ? "NULL" : ("'" + escapeSql(conn, s.dob) + "'");

        std::string sql =
            "INSERT INTO students ("
            "student_id, first_name, surname, address, gender, dob, mobile, email, "
            "guardian_first_name, guardian_surname, guardian_address, guardian_mobile, guardian_email, "
            "course_name, course_code, faculty, dean, course_leader"
            ") VALUES ('" +
            escapeSql(conn, s.studentId) + "', '" +
            escapeSql(conn, s.firstName) + "', '" +
            escapeSql(conn, s.surname) + "', '" +
            escapeSql(conn, s.address) + "', '" +
            escapeSql(conn, s.gender) + "', " +
            dobSql + ", '" +
            escapeSql(conn, s.mobile) + "', '" +
            escapeSql(conn, s.email) + "', '" +
            escapeSql(conn, s.guardianFirstName) + "', '" +
            escapeSql(conn, s.guardianSurname) + "', '" +
            escapeSql(conn, s.guardianAddress) + "', '" +
            escapeSql(conn, s.guardianMobile) + "', '" +
            escapeSql(conn, s.guardianEmail) + "', '" +
            escapeSql(conn, s.courseName) + "', '" +
            escapeSql(conn, s.courseCode) + "', '" +
            escapeSql(conn, s.faculty) + "', '" +
            escapeSql(conn, s.dean) + "', '" +
            escapeSql(conn, s.courseLeader) + "')";

        if (mysql_query(conn, sql.c_str()) != 0) {
            std::cerr << "Բազայում պահպանելու սխալ. " << mysql_error(conn) << "\n\n";
        } else {
            std::cout << "Գրառումը հաջողությամբ պահպանվեց sms տվյալների բազայում։\n\n";
        }
        return;
    }
}

void deleteStudentFlow(MYSQL* conn) {
    std::cout << "\n--- ՈՒՍԱՆՈՂԻ ՀԵՌԱՑՈՒՄ ՑԱՆԿԻՑ ---\n";
    std::string targetId = trim(promptLine("Մուտքագրեք հեռացվող ուսանողի ID-ն (օր.՝ 3, կամ 0՝ չեղարկելու համար). ", false));

    if (targetId == "0") {
        std::cout << "Հեռացումը չեղարկվեց։\n\n";
        return;
    }

    std::string escapedId = escapeSql(conn, targetId);
    std::string checkSql =
        "SELECT first_name, surname, course_name FROM students WHERE student_id = '" + escapedId + "' LIMIT 1";

    if (mysql_query(conn, checkSql.c_str()) != 0) {
        std::cerr << "Որոնման սխալ. " << mysql_error(conn) << "\n\n";
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        std::cerr << "Արդյունքը ստանալու սխալ։\n\n";
        return;
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    if (!row) {
        mysql_free_result(res);
        std::cout << "«" << targetId << "» ID-ով ուսանող չի գտնվել։\n\n";
        return;
    }

    std::string fullName = std::string(row[0] ? row[0] : "") + " " + (row[1] ? row[1] : "");
    std::string course = row[2] ? row[2] : "";
    mysql_free_result(res);

    std::cout << "Գտնվեց. [ID: " << targetId << "] " << fullName << " (" << course << ")\n";
    std::string confirm = trim(promptLine("Վստա՞հ եք, որ ցանկանում եք հեռացնել այս ուսանողին (y/n). "));
    if (confirm.empty() || (confirm[0] != 'y' && confirm[0] != 'Y')) {
        std::cout << "Հեռացումը չեղարկվեց։\n\n";
        return;
    }

    std::string deleteSql = "DELETE FROM students WHERE student_id = '" + escapedId + "' LIMIT 1";
    if (mysql_query(conn, deleteSql.c_str()) != 0) {
        std::cerr << "Հեռացման սխալ. " << mysql_error(conn) << "\n\n";
    } else if (mysql_affected_rows(conn) == 0) {
        std::cout << "Ոչ մի գրառում չհեռացվեց։\n\n";
    } else {
        std::cout << "Ուսանողը («" << targetId << "») հաջողությամբ հեռացվեց բազայից։\n\n";
    }
}

bool confirmExit() {
    std::cout << "Վստա՞հ եք, որ ցանկանում եք դուրս գալ ծրագրից (y/n). ";
    std::string ans;
    std::getline(std::cin, ans);
    return (!ans.empty() && (ans[0] == 'y' || ans[0] == 'Y'));
}

int main() {
    MYSQL* conn = connectDatabase();
    if (!conn) {
        return 1;
    }

    showAllStudents(conn);

    while (true) {
        std::cout << "=== ԴՊՐՈՑԱԿԱՆ ԿԱՌԱՎԱՐՄԱՆ ՀԱՄԱԿԱՐԳ (C++ + MySQL) ===\n"
                  << "1. Ցուցադրել բոլոր ուսանողներին\n"
                  << "2. Ավելացնել նոր ուսանող\n"
                  << "3. Հեռացնել ուսանողին ցանկից\n"
                  << "4. Ելք\n"
                  << "Ընտրեք կետը. ";

        int choice = 0;
        if (!(std::cin >> choice)) {
            std::cout << "Մուտքագրեք թիվ 1-ից մինչև 4։\n\n";
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1:
                showAllStudents(conn);
                break;
            case 2:
                addStudentFlow(conn);
                showAllStudents(conn);
                break;
            case 3:
                deleteStudentFlow(conn);
                showAllStudents(conn);
                break;
            case 4:
                if (confirmExit()) {
                    mysql_close(conn);
                    std::cout << "Աշխատանքն ավարտվեց։\n";
                    return 0;
                }
                std::cout << "\n";
                break;
            default:
                std::cout << "Անհայտ ընտրություն։\n\n";
                break;
        }
    }
}