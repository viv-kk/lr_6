#include <iostream>
#include <pqxx/pqxx>
#include <string>
#include <iomanip>
#include <vector>
#include <fstream>

using namespace std;



void showMenu() {
    cout << "\nОрганизация мероприятий\n";
    
    cout << "\nПросмотр----------------\n";
    cout << "1. Все мероприятия\n";
    cout << "2. Все участники\n";
    
    cout << "\nРрегистрация, отзывы----\n";
    cout << "3. Активные регистрации\n";
    cout << "4. Зарегистрировать участника\n";
    cout << "5. Добавить отзыв\n";
    
    cout << "\nПоиск, фильтры----------\n";
    cout << "6. Мероприятия по категории\n";
    cout << "7. Поиск свободных мест\n";
    
    cout << "\nСтатистика--------------\n";
    cout << "8. Статистика мероприятий\n";
    cout << "9. Топ организаторов\n";
    cout << "10. Загруженность мест\n";
    cout << "11. Доходы по мероприятиям\n";
    cout << "12. Рейтинг мероприятий\n";
    
    cout << "\nДругие операции---------\n";
    cout << "13. Добавить мероприятие\n";
    cout << "14. Обновить статус мероприятия\n";
    cout << "15. Участники без регистраций\n";
    cout << "16. Самые популярные категории\n";
    
    cout << "\nSQL инъекции------------\n";
    cout << "17. Уязвимый поиск мероприятий\n";
    cout << "18. UNION-based инъекция\n";
    
    cout << "0. Выход\n";
}

int main() {
    pqxx::connection* conn = nullptr;
    
    try {
        conn = new pqxx::connection("host=localhost port=5432 dbname=event_management_db user=postgres password=postgres");
    } catch (const exception &e) {
        cout << "Ошибка подключения: " << e.what() << endl;
    }
    
    showMenu();
    
    int choice;
    
    do {
        cout << "\nВыбор: ";
        cin >> choice;
        cin.ignore();
        if (choice == 0) {
            cout << "\nВыход\n";
            break;
        }
        if (!conn || !conn->is_open()) {
            cout << "Соединение с бд разорвано" << endl;
            continue;
        }
        try {
            pqxx::work txn(*conn);
            
            switch(choice) {
                case 1: {
                    cout << "\n=== ВСЕ МЕРОПРИЯТИЯ ===\n";
                    pqxx::result res = txn.exec(
                        "SELECT e.event_id, e.title, cat.name as category, "
                        "o.name as organizer, v.name as venue, "
                        "TO_CHAR(e.start_time, 'DD.MM.YYYY HH24:MI') as start_date, "
                        "e.status, e.max_participants, "
                        "COUNT(r.registration_id) as registered "
                        "FROM events e "
                        "JOIN categories cat ON e.category_id = cat.category_id "
                        "JOIN organizers o ON e.organizer_id = o.organizer_id "
                        "JOIN venues v ON e.venue_id = v.venue_id "
                        "LEFT JOIN registrations r ON e.event_id = r.event_id "
                        "GROUP BY e.event_id, cat.name, o.name, v.name "
                        "ORDER BY e.start_time DESC"
                    );
                    
                    cout << left << setw(5) << "ID" 
                         << setw(30) << "Название"
                         << setw(15) << "Категория"
                         << setw(20) << "Начало"
                         << setw(12) << "Статус"
                         << setw(8) << "Запись"
                         << endl;
                    cout << string(100, '-') << endl;
                    
                    for (const auto& row : res) {
                        cout << left << setw(5) << row["event_id"].as<int>()
                             << setw(30) << row["title"].c_str()
                             << setw(15) << row["category"].c_str()
                             << setw(20) << row["start_date"].c_str()
                             << setw(12) << row["status"].c_str()
                             << setw(8) << (row["registered"].as<string>() + "/" + row["max_participants"].as<string>())
                             << endl;
                    }
                    cout << "\nВсего: " << res.size() << " мероприятий\n";
                    break;
                }
                
                case 2: {
                    cout << "\n=== ВСЕ УЧАСТНИКИ ===\n";
                    pqxx::result res = txn.exec(
                        "SELECT p.participant_id, p.first_name, p.last_name, "
                        "p.email, p.membership_level, p.registration_date, "
                        "COUNT(r.registration_id) as events_count, "
                        "SUM(CASE WHEN r.payment_status = 'paid' THEN 1 ELSE 0 END) as paid_events "
                        "FROM participants p "
                        "LEFT JOIN registrations r ON p.participant_id = r.participant_id "
                        "GROUP BY p.participant_id "
                        "ORDER BY p.registration_date DESC"
                    );
                    
                    cout << left << setw(5) << "ID"
                         << setw(20) << "Имя"
                         << setw(15) << "Уровень"
                         << setw(12) << "Регистрация"
                         << setw(10) << "Мероприятий"
                         << endl;
                    cout << string(70, '-') << endl;
                    
                    for (const auto& row : res) {
                        cout << left << setw(5) << row["participant_id"].as<int>()
                             << setw(20) << (string(row["first_name"].c_str()) + " " + row["last_name"].c_str())
                             << setw(15) << row["membership_level"].c_str()
                             << setw(12) << row["registration_date"].as<string>()
                             << setw(10) << row["events_count"].as<int>()
                             << endl;
                    }
                    break;
                }
                
                case 3: {
                    cout << "\n=== АКТИВНЫЕ РЕГИСТРАЦИИ ===\n";
                    pqxx::result res = txn.exec(
                        "SELECT r.registration_id, e.title, "
                        "p.first_name || ' ' || p.last_name as participant, "
                        "r.ticket_type, r.payment_status, r.payment_amount, "
                        "TO_CHAR(r.registration_date, 'DD.MM.YYYY HH24:MI') as reg_date "
                        "FROM registrations r "
                        "JOIN events e ON r.event_id = e.event_id "
                        "JOIN participants p ON r.participant_id = p.participant_id "
                        "WHERE e.status IN ('registration', 'ongoing') "
                        "ORDER BY r.registration_date DESC"
                    );
                    
                    if (res.size() == 0) {
                        cout << "Нет активных регистраций\n";
                    } else {
                        for (const auto& row : res) {
                            cout << "Регистрация ID:" << row["registration_id"].as<int>()
                                 << "\n   Мероприятие: " << row["title"].c_str()
                                 << "\n   Участник: " << row["participant"].c_str()
                                 << "\n   Билет: " << row["ticket_type"].c_str()
                                 << ", Статус: " << row["payment_status"].c_str()
                                 << ", Сумма: " << row["payment_amount"].as<string>() << "₽"
                                 << "\n   Дата: " << row["reg_date"].c_str() << "\n" << endl;
                        }
                    }
                    break;
                }
                
                case 4: {
                    cout << "\n=== РЕГИСТРАЦИЯ УЧАСТНИКА ===\n";
                    
                    int event_id, participant_id;
                    string ticket_type;
                    
                    cout << "ID мероприятия: ";
                    cin >> event_id;
                    cout << "ID участника: ";
                    cin >> participant_id;
                    cin.ignore();
                    
                    cout << "Тип билета (standard/vip/premium/student): ";
                    getline(cin, ticket_type);
                    
                    pqxx::params check_params;//доступны места
                    check_params.append(event_id);
                    
                    pqxx::result check = txn.exec(
                        "SELECT e.max_participants, COUNT(r.registration_id) as registered "
                        "FROM events e "
                        "LEFT JOIN registrations r ON e.event_id = r.event_id "
                        "WHERE e.event_id = $1 AND e.status IN ('registration', 'planned') "
                        "GROUP BY e.event_id",
                        check_params
                    );
                    
                    if (check.size() == 0) {
                        cout << "Мероприятие не найдено или регистрация закрыта!\n";
                        break;
                    }
                    
                    int max = check[0]["max_participants"].as<int>();
                    int registered = check[0]["registered"].as<int>();
                    
                    if (registered >= max) {
                        cout << "Нет свободных мест. Зарегистрировано: " << registered << "/" << max << "\n";
                        break;
                    }
                    
                    double amount = 0;//стоимость билета
                    if (ticket_type == "vip") amount = 15000;
                    else if (ticket_type == "premium") amount = 10000;
                    else if (ticket_type == "standard") amount = 5000;
                    else if (ticket_type == "student") amount = 3000;
                    
                    try {//сама регистрация
                        pqxx::params params;
                        params.append(event_id);
                        params.append(participant_id);
                        params.append(ticket_type);
                        params.append(amount);
                        
                        txn.exec(
                            "INSERT INTO registrations (event_id, participant_id, ticket_type, payment_amount, payment_status) "
                            "VALUES ($1, $2, $3, $4, 'pending')",
                            params
                        );
                        
                        cout << "Участник зарегистрирован! ID регистрации будет присвоен автоматически.\n";
                        cout << "Сумма к оплате: " << amount << "₽\n";
                    } catch (const exception& e) {
                        cout << "Ошибка: " << e.what() << "\n";
                        cout << "Возможно, участник уже зарегистрирован на это мероприятие.\n";
                    }
                    break;
                }
                
                case 5: {
                    cout << "\n=== ДОБАВЛЕНИЕ ОТЗЫВА ===\n";
                    
                    int event_id, participant_id, rating;
                    string comment;
                    
                    cout << "ID мероприятия: ";
                    cin >> event_id;
                    cout << "ID участника: ";
                    cin >> participant_id;
                    cout << "Оценка (1-5): ";
                    cin >> rating;
                    cin.ignore();
                    
                    cout << "Комментарий: ";
                    getline(cin, comment);
                    
                    pqxx::params check_params;//был ли на мероприятии
                    check_params.append(event_id);
                    check_params.append(participant_id);
                    
                    pqxx::result check = txn.exec(
                        "SELECT 1 FROM registrations "
                        "WHERE event_id = $1 AND participant_id = $2 AND payment_status = 'paid'",
                        check_params
                    );
                    
                    if (check.size() == 0) {
                        cout << "Участник не посещал это мероприятие!\n";
                        break;
                    }
                    
                    pqxx::params params;//добавляем отзыв
                    params.append(event_id);
                    params.append(participant_id);
                    params.append(rating);
                    params.append(comment);
                    
                    txn.exec(
                        "INSERT INTO reviews (event_id, participant_id, rating, comment) "
                        "VALUES ($1, $2, $3, $4)",
                        params
                    );
                    
                    cout << "Отзыв добавлен успешно!\n";
                    break;
                }
                
                case 6: {
                    cout << "\n=== МЕРОПРИЯТИЯ ПО КАТЕГОРИИ ===\n";
                    
                    cout << "Доступные категории:\n";
                    pqxx::result cats = txn.exec("SELECT category_id, name FROM categories ORDER BY name");
                    for (const auto& cat : cats) {
                        cout << "ID " << cat["category_id"].as<int>() << ": " << cat["name"].c_str() << endl;
                    }
                    
                    int category_id;
                    cout << "\nВведите ID категории: ";
                    cin >> category_id;
                    cin.ignore();
                    
                    pqxx::params params;
                    params.append(category_id);
                    
                    pqxx::result res = txn.exec(
                        "SELECT e.event_id, e.title, o.name as organizer, "
                        "TO_CHAR(e.start_time, 'DD.MM.YYYY HH24:MI') as start_date, "
                        "e.status, COUNT(r.registration_id) as registered "
                        "FROM events e "
                        "JOIN organizers o ON e.organizer_id = o.organizer_id "
                        "LEFT JOIN registrations r ON e.event_id = r.event_id "
                        "WHERE e.category_id = $1 "
                        "GROUP BY e.event_id, o.name "
                        "ORDER BY e.start_time",
                        params
                    );
                    
                    if (res.size() == 0) {
                        cout << "Мероприятий в этой категории не найдено\n";
                    } else {
                        cout << "\nНайдено " << res.size() << " мероприятий:\n";
                        for (const auto& row : res) {
                            cout << "• " << row["title"].c_str()
                                 << " (" << row["organizer"].c_str() << ")"
                                 << " - " << row["start_date"].c_str()
                                 << " [" << row["status"].c_str() << "]"
                                 << " Записалось: " << row["registered"].as<int>() << endl;
                        }
                    }
                    break;
                }
                
                case 7: {
                    cout << "\n=== ПОИСК СВОБОДНЫХ МЕСТ ===\n";
                    
                    pqxx::result res = txn.exec(
                        "SELECT e.event_id, e.title, v.name as venue, "
                        "e.max_participants, COUNT(r.registration_id) as registered, "
                        "(e.max_participants - COUNT(r.registration_id)) as free_places "
                        "FROM events e "
                        "JOIN venues v ON e.venue_id = v.venue_id "
                        "LEFT JOIN registrations r ON e.event_id = r.event_id "
                        "WHERE e.status IN ('registration', 'planned') "
                        "GROUP BY e.event_id, v.name "
                        "HAVING (e.max_participants - COUNT(r.registration_id)) > 0 "
                        "ORDER BY free_places DESC"
                    );
                    
                    if (res.size() == 0) {
                        cout << "Нет мероприятий со свободными местами\n";
                    } else {
                        cout << "Мероприятия со свободными местами:\n";
                        for (const auto& row : res) {
                            cout << "• " << row["title"].c_str()
                                 << " (" << row["venue"].c_str() << ")"
                                 << " - свободно " << row["free_places"].as<int>()
                                 << " из " << row["max_participants"].as<int>() << " мест\n";
                        }
                    }
                    break;
                }
                
                case 8: {
                    cout << "\n=== СТАТИСТИКА МЕРОПРИЯТИЙ ===\n";
                    
                    pqxx::result stats = txn.exec(
                        "SELECT "
                        "(SELECT COUNT(*) FROM events) as total_events, "
                        "(SELECT COUNT(*) FROM events WHERE status = 'completed') as completed, "
                        "(SELECT COUNT(*) FROM events WHERE status = 'ongoing') as ongoing, "
                        "(SELECT COUNT(*) FROM events WHERE status = 'planned') as planned, "
                        "(SELECT COUNT(*) FROM participants) as total_participants, "
                        "(SELECT COUNT(*) FROM registrations) as total_registrations, "
                        "(SELECT ROUND(AVG(rating)::numeric, 1) FROM reviews) as avg_rating, "
                        "(SELECT SUM(budget) FROM events) as total_budget"
                    );
                    
                    auto row = stats[0];
                    cout << "Общая статистика:\n";
                    cout << "• Всего мероприятий: " << row["total_events"].as<int>() << "\n";
                    cout << "   - Завершено: " << row["completed"].as<int>() << "\n";
                    cout << "   - В процессе: " << row["ongoing"].as<int>() << "\n";
                    cout << "   - Запланировано: " << row["planned"].as<int>() << "\n";
                    cout << "Всего участников: " << row["total_participants"].as<int>() << "\n";
                    cout << "Всего регистраций: " << row["total_registrations"].as<int>() << "\n";
                    cout << "Средний рейтинг: " << (row["avg_rating"].is_null() ? "нет данных" : row["avg_rating"].c_str()) << "/5\n";
                    cout << "Общий бюджет: " << (row["total_budget"].is_null() ? "0" : row["total_budget"].c_str()) << "₽\n";
                    
                    cout << "\nПо месяцам:\n";
                    pqxx::result monthly = txn.exec(
                        "SELECT TO_CHAR(DATE_TRUNC('month', start_time), 'YYYY-MM') as month, "
                        "COUNT(*) as events_count, "
                        "COALESCE(SUM(budget), 0) as total_budget "
                        "FROM events "
                        "GROUP BY DATE_TRUNC('month', start_time) "
                        "ORDER BY month DESC"
                    );
                    
                    for (const auto& mrow : monthly) {
                        cout << "   " << mrow["month"].c_str() << ": " << mrow["events_count"].as<int>()
                             << " мероприятий, " << fixed << setprecision(0) << mrow["total_budget"].as<double>() << "₽\n";
                    }
                    break;
                }
                
                case 9: {
                    cout << "\n=== ТОП ОРГАНИЗАТОРОВ ===\n";
                    
                    pqxx::result res = txn.exec(
                        "SELECT o.name, o.rating, "
                        "COUNT(e.event_id) as events_count, "
                        "ROUND(AVG(e.budget)::numeric, 2) as avg_budget, "//ср бюджет
                        "COALESCE(SUM(e.budget), 0) as total_budget "
                        "FROM organizers o "
                        "JOIN events e ON o.organizer_id = e.organizer_id "
                        "WHERE e.status != 'cancelled' "//без отмененных
                        "GROUP BY o.organizer_id, o.name, o.rating "
                        "HAVING COUNT(e.event_id) >= 2 "
                        "ORDER BY events_count DESC, o.rating DESC"
                    );
                    
                    if (res.size() == 0) {
                        cout << "Нет организаторов с 2+ мероприятиями\n";
                    } else {
                        cout << "Организаторы с 2+ мероприятиями:\n";
                        for (const auto& row : res) {
                            cout << row["name"].c_str() << " *" << row["rating"].as<string>()
                                 << "\n   Мероприятий: " << row["events_count"].as<int>()
                                 << ", Средний бюджет: " << row["avg_budget"].as<string>() << "₽"
                                 << ", Общий бюджет: " << row["total_budget"].as<string>() << "₽\n" << endl;
                        }
                    }
                    break;
                }
                
                case 10: {
                    cout << "\n=== ЗАГРУЖЕННОСТЬ МЕСТ ===\n";
                    
                    pqxx::result res = txn.exec(
                        "SELECT v.name, v.capacity, "
                        "(SELECT COUNT(*) FROM events e2 "//подзапрос сколько предстоящих меропр
                        "WHERE e2.venue_id = v.venue_id "//св по айди
                        "AND e2.start_time > CURRENT_TIMESTAMP) as upcoming_events, "
                        "(SELECT COALESCE(SUM(e3.max_participants), 0) FROM events e3 "//подзапрос
                        "WHERE e3.venue_id = v.venue_id "//сумма планируемых уч
                        "AND e3.status IN ('registration', 'planned') "
                        "AND e3.start_time > CURRENT_TIMESTAMP) as total_planned_capacity "
                        "FROM venues v "
                        "ORDER BY upcoming_events DESC"
                    );
                    
                    cout << "Загруженность мест проведения (предстоящие мероприятия):\n";
                    for (const auto& row : res) {
                        int capacity = row["capacity"].as<int>();
                        int total_planned = row["total_planned_capacity"].is_null() ? 0 : row["total_planned_capacity"].as<int>();
                        
                        double load = 0;//загрузка плен/вместимость
                        if (capacity > 0 && row["upcoming_events"].as<int>() > 0) {
                            load = (total_planned * 100.0) / capacity;
                        }
                        
                        cout << row["name"].c_str()
                             << "\n   Вместимость: " << capacity
                             << ", Предстоящих мероприятий: " << row["upcoming_events"].as<int>();
                        
                        if (row["upcoming_events"].as<int>() > 0) {
                            cout << "\n   Планируемая загрузка: " << fixed << setprecision(1) << load << "%\n" << endl;
                        } else {
                            cout << "\n   Нет предстоящих мероприятий\n" << endl;
                        }
                    }
                    break;
                }
                
                case 11: {
                    cout << "\n=== ДОХОДЫ ПО МЕРОПРИЯТИЯМ ===\n";
                    
                    pqxx::result res = txn.exec(
                        "SELECT e.event_id, e.title, e.status, "
                        "COUNT(DISTINCT r.registration_id) as participants, "
                        "COALESCE(SUM(CASE WHEN r.payment_status = 'paid' THEN r.payment_amount ELSE 0 END), 0) as revenue, "
                        "CASE WHEN COUNT(CASE WHEN r.payment_status = 'paid' THEN 1 END) > 0 "
                        "THEN ROUND(AVG(CASE WHEN r.payment_status = 'paid' THEN r.payment_amount END)::numeric, 2) "
                        "ELSE 0 END as avg_ticket_price "
                        "FROM events e "
                        "LEFT JOIN registrations r ON e.event_id = r.event_id "
                        "GROUP BY e.event_id, e.title, e.status "
                        "HAVING COALESCE(SUM(CASE WHEN r.payment_status = 'paid' THEN r.payment_amount ELSE 0 END), 0) > 0 "
                        "ORDER BY revenue DESC"
                    );
                    
                    cout << "Доходы от мероприятий:\n";
                    double total_revenue = 0;
                    
                    if (res.size() == 0) {
                        cout << "Нет данных о доходах\n";
                    } else {
                        for (const auto& row : res) {
                            double revenue = row["revenue"].as<double>();
                            total_revenue += revenue;
                            
                            cout << row["title"].c_str()
                                 << " [" << row["status"].c_str() << "]"
                                 << "\n   Участников: " << row["participants"].as<int>()
                                 << ", Доход: " << fixed << setprecision(2) << revenue << "₽"
                                 << ", Средний билет: " << row["avg_ticket_price"].as<string>() << "₽\n" << endl;
                        }
                        cout << "Общий доход: " << fixed << setprecision(2) << total_revenue << "₽\n";
                    }
                    break;
                }
                
                case 12: {
                    cout << "\n=== РЕЙТИНГ МЕРОПРИЯТИЙ ===\n";
                    
                    pqxx::result res = txn.exec(
                        "SELECT e.event_id, e.title, cat.name as category, "
                        "COUNT(DISTINCT r.registration_id) as participants, "
                        "ROUND(AVG(rev.rating)::numeric, 1) as avg_rating, "
                        "COUNT(DISTINCT rev.review_id) as reviews_count "
                        "FROM events e "
                        "JOIN categories cat ON e.category_id = cat.category_id "
                        "LEFT JOIN registrations r ON e.event_id = r.event_id "
                        "LEFT JOIN reviews rev ON e.event_id = rev.event_id "
                        "WHERE e.status = 'completed' "
                        "GROUP BY e.event_id, e.title, cat.name "
                        "HAVING COUNT(DISTINCT rev.review_id) >= 1 "
                        "ORDER BY avg_rating DESC NULLS LAST, participants DESC"
                    );
                    
                    if (res.size() == 0) {
                        cout << "Нет завершенных мероприятий с отзывами\n";
                    } else {
                        cout << "Рейтинг завершенных мероприятий:\n";
                        int rank = 1;
                        for (const auto& row : res) {
                            cout << rank++ << ". «" << row["title"].c_str() << "» [" << row["category"].c_str() << "]\n"
                                 << "   ★ " << row["avg_rating"].as<string>()
                                 << "/5 (" << row["reviews_count"].as<int>() << " отзывов)"
                                 << ", Участников: " << row["participants"].as<int>() << "\n" << endl;
                        }
                    }
                    break;
                }
                
                case 13: {
                    cout << "\n=== ДОБАВЛЕНИЕ МЕРОПРИЯТИЯ ===\n";
                    
                    string title, description, start_time, end_time;
                    int organizer_id, category_id, venue_id, max_participants;
                    double budget;
                    
                    cout << "Название: ";
                    getline(cin, title);
                    cout << "Описание: ";
                    getline(cin, description);
                    cout << "Дата и время начала (ГГГГ-ММ-ДД ЧЧ:ММ): ";
                    getline(cin, start_time);
                    cout << "Дата и время окончания (ГГГГ-ММ-ДД ЧЧ:ММ): ";
                    getline(cin, end_time);
                    cout << "ID организатора: ";
                    cin >> organizer_id;
                    cout << "ID категории: ";
                    cin >> category_id;
                    cout << "ID места проведения: ";
                    cin >> venue_id;
                    cout << "Макс. участников: ";
                    cin >> max_participants;
                    cout << "Бюджет: ";
                    cin >> budget;
                    cin.ignore();
                    
                    try {
                        pqxx::params params;
                        params.append(title);
                        params.append(description);
                        params.append(start_time);
                        params.append(end_time);
                        params.append(organizer_id);
                        params.append(category_id);
                        params.append(venue_id);
                        params.append(max_participants);
                        params.append(budget);
                        
                        pqxx::result res = txn.exec(
                            "INSERT INTO events (title, description, start_time, end_time, "
                            "organizer_id, category_id, venue_id, max_participants, budget, status) "
                            "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, 'planned') "
                            "RETURNING event_id",
                            params
                        );
                        
                        int event_id = res[0][0].as<int>();
                        cout << "Мероприятие добавлено. ID: " << event_id << "\n";
                    } catch (const exception& e) {
                        cout << "Ошибка: " << e.what() << "\n";
                    }
                    break;
                }
                
                case 14: {
                    cout << "\n=== ОБНОВЛЕНИЕ СТАТУСА МЕРОПРИЯТИЯ ===\n";
                    
                    int event_id;
                    string status;
                    
                    cout << "ID мероприятия: ";
                    cin >> event_id;
                    cin.ignore();
                    
                    cout << "Новый статус (planned/registration/ongoing/completed/cancelled): ";
                    getline(cin, status);
                    
                    pqxx::params params;
                    params.append(status);
                    params.append(event_id);
                    
                    int updated = txn.exec(
                        "UPDATE events SET status = $1 WHERE event_id = $2",
                        params
                    ).affected_rows();
                    
                    if (updated > 0) {
                        cout << "Статус обновлен.\n";
                    } else {
                        cout << "Мероприятие не найдено\n";
                    }
                    break;
                }
                
                case 15: {
                    cout << "\n=== УЧАСТНИКИ БЕЗ РЕГИСТРАЦИЙ ===\n";
                    
                    pqxx::result res = txn.exec(
                        "SELECT p.participant_id, p.first_name, p.last_name, p.email, "
                        "p.registration_date, p.membership_level "
                        "FROM participants p "
                        "LEFT JOIN registrations r ON p.participant_id = r.participant_id "
                        "WHERE r.registration_id IS NULL "
                        "ORDER BY p.registration_date DESC"
                    );
                    
                    if (res.size() == 0) {
                        cout << "Все участники зарегистрированы на мероприятия\n";
                    } else {
                        cout << "Участники без регистраций (" << res.size() << "):\n";
                        for (const auto& row : res) {
                            cout  << row["first_name"].c_str() << " " << row["last_name"].c_str()
                                 << " (" << row["email"].c_str() << ")"
                                 << " - уровень: " << row["membership_level"].c_str()
                                 << ", зарегистрирован: " << row["registration_date"].as<string>() << endl;
                        }
                    }
                    break;
                }
                
                case 16: {
                    cout << "\n=== САМЫЕ ПОПУЛЯРНЫЕ КАТЕГОРИИ ===\n";
                    
                    pqxx::result res = txn.exec(
                        "SELECT c.name, "
                        "COUNT(DISTINCT e.event_id) as events_count, "
                        "COALESCE(SUM(DISTINCT CASE WHEN r.payment_status = 'paid' THEN 1 END), 0) as paid_participants, "
                        "ROUND(COALESCE(AVG(e.budget), 0)::numeric, 2) as avg_budget, "
                        "ROUND(COALESCE(AVG(rev.avg_rating), 0)::numeric, 1) as avg_rating "
                        "FROM categories c "
                        "LEFT JOIN events e ON c.category_id = e.category_id "
                        "LEFT JOIN registrations r ON e.event_id = r.event_id "
                        "LEFT JOIN ("
                        "    SELECT event_id, AVG(rating) as avg_rating "
                        "    FROM reviews GROUP BY event_id"
                        ") rev ON e.event_id = rev.event_id "
                        "GROUP BY c.category_id, c.name "
                        "ORDER BY events_count DESC, paid_participants DESC"
                    );
                    
                    cout << "Популярность категорий:\n";
                    for (const auto& row : res) {
                        cout << row["name"].c_str()
                             << "\n   Мероприятий: " << row["events_count"].as<int>()
                             << ", Оплативших участников: " << row["paid_participants"].as<int>()
                             << "\n   Средний бюджет: " << row["avg_budget"].as<string>() << "₽"
                             << ", Средний рейтинг: " << row["avg_rating"].as<string>() << "/5\n" << endl;
                    }
                    break;
                }
                
                case 17: {
                    cout << "\n=== SQL-ИНЪЕКЦИЯ Уязвимый поиск ===\n";
                    cout << "Введите название мероприятия для поиска: ";
                    string search;
                    getline(cin, search);
                    
                    string vulnerable = "SELECT title, description FROM events WHERE title LIKE '%" + search + "%'";
                    
                    cout << "\nВыполняемый запрос:\n" << vulnerable << "\n\n";
                    cout << "Пример инъекции: ' OR '1'='1' --\n";
                    cout << "Тогда запрос станет: SELECT ... WHERE title LIKE '%' OR '1'='1' --%'\n";
                    cout << "И покажет ВСЕ мероприятия!\n\n";
                    
                    try {
                        pqxx::result res = txn.exec(vulnerable);
                        
                        if (res.size() == 0) {
                            cout << "Не найдено\n";
                        } else {
                            cout << "Найдено " << res.size() << " мероприятий:\n";
                            for (const auto& row : res) {
                                cout << row["title"].c_str() << endl;
                            }
                        }
                    } catch (const exception& e) {
                        cout << "Ошибка: " << e.what() << endl;
                    }
                    break;
                }
                
                case 18: {
                    cout << "\n=== SQL-ИНЪЕКЦИЯ UNION-based ===\n";
                    cout << "Введите ID категории для поиска мероприятий: ";
                    string cat_id;
                    getline(cin, cat_id);
                    
                    string union_sql = "SELECT title, description FROM events WHERE category_id = " + cat_id;
                    
                    cout << "\nВыполняемый запрос:\n" << union_sql << "\n\n";
                    cout << "Пример инъекции: 1 UNION SELECT email, subscription_type FROM users --\n";
                    cout << "Покажет email и типы подписки пользователей!\n\n";
                    cout << "Защита: используйте параметризованные запросы:\n";
                    cout << "SELECT ... WHERE category_id = $1\n";
                    
                    try {
                        pqxx::result res = txn.exec(union_sql);
                        
                        if (res.size() == 0) {
                            cout << "Не найдено\n";
                        } else {
                            cout << "Результат (" << res.size() << " записей):\n";
                            for (const auto& row : res) {
                                cout << "| " << row[0].c_str() << " | " << row[1].c_str() << " |\n";
                            }
                        }
                    } catch (const exception& e) {
                        cout << "Ошибка: " << e.what() << endl;
                    }
                    break;
                }
                
                default:
                    cout << "Неправильный выбор\n";
            }
            
            if (choice != 0 && choice != 27 && choice != 26) {
                txn.commit();
            }
            
        } catch (const exception &e) {
            cerr << "Ошибка: " << e.what() << endl;
        }
        
    } while (choice != 0);
    if (conn) {
        delete conn;
    }
    
    return 0;
}