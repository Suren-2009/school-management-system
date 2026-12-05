#include <iostream>
#include <mysql/mysql.h>

int main() {
    const char* DB_HOST = "127.0.0.1";
    const char* DB_USER = "root";
    const char* DB_PASS = "YourNewPassword";
    const char* DB_NAME = "sms";
    unsigned int DB_PORT = 3306;

    MYSQL* conn = mysql_init(nullptr);
    if (!conn) {
        std::cerr << "Ошибка инициализации mysql_init()\n";
        return 1;
    }

    mysql_options(conn, MYSQL_SET_CHARSET_NAME, "utf8mb4");

    if (!mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS, DB_NAME, DB_PORT, nullptr, 0)) {
        std::cerr << "Ошибка подключения к MySQL: " << mysql_error(conn) << "\n";
        mysql_close(conn);
        return 1;
    }

    std::cout << "Успешное подключение к базе sms!\n\n";

    if (mysql_query(conn, "SELECT student_id, first_name, surname, course_name FROM students")) {
        std::cerr << "Ошибка SQL-запроса: " << mysql_error(conn) << "\n";
        mysql_close(conn);
        return 1;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (res) {
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            std::cout << (row[0] ? row[0] : "") << " | "
                      << (row[1] ? row[1] : "") << " "
                      << (row[2] ? row[2] : "") << " | "
                      << (row[3] ? row[3] : "") << "\n";
        }
        mysql_free_result(res);
    }

    mysql_close(conn);
    return 0;
}