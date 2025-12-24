-- Создание базы данных
DROP DATABASE IF EXISTS event_management_db;
CREATE DATABASE event_management_db;

\c event_management_db

-- Таблица организаторов
CREATE TABLE organizers (
    organizer_id SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    email VARCHAR(100) UNIQUE NOT NULL,
    phone VARCHAR(20),
    rating DECIMAL(3,2) CHECK (rating >= 1 AND rating <= 5),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Таблица участников
CREATE TABLE participants (
    participant_id SERIAL PRIMARY KEY,
    first_name VARCHAR(50) NOT NULL,
    last_name VARCHAR(50) NOT NULL,
    email VARCHAR(100) UNIQUE NOT NULL,
    phone VARCHAR(20),
    registration_date DATE DEFAULT CURRENT_DATE,
    membership_level VARCHAR(20) CHECK (membership_level IN ('basic', 'premium', 'vip'))
);

-- Таблица категорий мероприятий
CREATE TABLE categories (
    category_id SERIAL PRIMARY KEY,
    name VARCHAR(50) NOT NULL UNIQUE,
    description TEXT
);

-- Таблица мест проведения
CREATE TABLE venues (
    venue_id SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    address TEXT NOT NULL,
    city VARCHAR(50),
    capacity INTEGER CHECK (capacity > 0),
    cost_per_hour DECIMAL(10,2),
    rating DECIMAL(3,2) CHECK (rating >= 1 AND rating <= 5)
);

-- Таблица мероприятий
CREATE TABLE events (
    event_id SERIAL PRIMARY KEY,
    title VARCHAR(200) NOT NULL,
    description TEXT,
    start_time TIMESTAMP NOT NULL,
    end_time TIMESTAMP NOT NULL,
    organizer_id INTEGER REFERENCES organizers(organizer_id) ON DELETE CASCADE,
    category_id INTEGER REFERENCES categories(category_id) ON DELETE SET NULL,
    venue_id INTEGER REFERENCES venues(venue_id) ON DELETE SET NULL,
    budget DECIMAL(12,2),
    max_participants INTEGER,
    status VARCHAR(20) CHECK (status IN ('planned', 'registration', 'ongoing', 'completed', 'cancelled')),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    CHECK (end_time > start_time)
);

-- Таблица регистраций
CREATE TABLE registrations (
    registration_id SERIAL PRIMARY KEY,
    event_id INTEGER REFERENCES events(event_id) ON DELETE CASCADE,
    participant_id INTEGER REFERENCES participants(participant_id) ON DELETE CASCADE,
    registration_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    payment_status VARCHAR(20) CHECK (payment_status IN ('pending', 'paid', 'refunded', 'cancelled')),
    ticket_type VARCHAR(30) CHECK (ticket_type IN ('standard', 'vip', 'premium', 'student')),
    payment_amount DECIMAL(10,2),
    special_requests TEXT,
    UNIQUE(event_id, participant_id)
);

-- Таблица отзывов
CREATE TABLE reviews (
    review_id SERIAL PRIMARY KEY,
    event_id INTEGER REFERENCES events(event_id) ON DELETE CASCADE,
    participant_id INTEGER REFERENCES participants(participant_id) ON DELETE CASCADE,
    rating INTEGER CHECK (rating >= 1 AND rating <= 5),
    comment TEXT,
    review_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Индексы для улучшения производительности
CREATE INDEX idx_events_date ON events(start_time);
CREATE INDEX idx_registrations_event ON registrations(event_id);
CREATE INDEX idx_registrations_participant ON registrations(participant_id);
CREATE INDEX idx_reviews_event ON reviews(event_id);

-- Вставка тестовых данных
INSERT INTO organizers (name, email, phone, rating) VALUES
('ИТ-Академия', 'info@it-academy.ru', '+7-999-111-22-33', 4.8),
('Бизнес-Клуб', 'contact@business-club.com', '+7-999-222-33-44', 4.5),
('Творческая Мастерская', 'hello@creative.ru', '+7-999-333-44-55', 4.7),
('Спортивная Лига', 'sport@league.org', '+7-999-444-55-66', 4.9),
('Научное Общество', 'science@society.edu', '+7-999-555-66-77', 4.6);

INSERT INTO categories (name, description) VALUES
('Конференция', 'Мероприятия с докладами и обсуждениями'),
('Мастер-класс', 'Практические занятия и обучение'),
('Хакатон', 'Соревнования по программированию'),
('Выставка', 'Демонстрация продуктов и технологий'),
('Семинар', 'Образовательные мероприятия'),
('Фестиваль', 'Культурные и развлекательные события'),
('Тренинг', 'Психологические и бизнес-тренинги');

INSERT INTO venues (name, address, city, capacity, cost_per_hour, rating) VALUES
('Конгресс-холл "Столица"', 'ул. Тверская, д. 1', 'Москва', 1000, 80000.00, 4.8),
('Бизнес-центр "Технопарк"', 'пр. Мира, д. 119', 'Москва', 300, 35000.00, 4.5),
('Коворкинг "Креатив"', 'ул. Рождественка, д. 12', 'Москва', 150, 18000.00, 4.3),
('Отель "Премиум"', 'Кутузовский пр., д. 2/1', 'Москва', 500, 65000.00, 4.7),
('Спортивный комплекс "Олимп"', 'ул. Лужники, д. 24', 'Москва', 2000, 120000.00, 4.9),
('Университетский центр', 'Ленинские горы, д. 1', 'Москва', 800, 45000.00, 4.4);

INSERT INTO participants (first_name, last_name, email, phone, registration_date, membership_level) VALUES
('Александр', 'Иванов', 'alex.ivanov@mail.ru', '+7-916-123-45-67', '2024-01-15', 'vip'),
('Екатерина', 'Петрова', 'ekaterina.petrova@gmail.com', '+7-916-234-56-78', '2024-02-20', 'premium'),
('Дмитрий', 'Сидоров', 'dmitry.sidorov@yandex.ru', '+7-916-345-67-89', '2024-03-10', 'basic'),
('Ольга', 'Кузнецова', 'olga.kuznetsova@mail.ru', '+7-916-456-78-90', '2024-01-25', 'premium'),
('Михаил', 'Смирнов', 'mikhail.smirnov@gmail.com', '+7-916-567-89-01', '2024-04-05', 'vip'),
('Анна', 'Попова', 'anna.popova@yandex.ru', '+7-916-678-90-12', '2024-02-15', 'basic'),
('Сергей', 'Васильев', 'sergey.vasilyev@mail.ru', '+7-916-789-01-23', '2024-03-30', 'premium'),
('Татьяна', 'Новикова', 'tatyana.novikova@gmail.com', '+7-916-890-12-34', '2024-01-10', 'vip'),
('Андрей', 'Федоров', 'andrey.fedorov@yandex.ru', '+7-916-901-23-45', '2024-04-20', 'basic'),
('Мария', 'Морозова', 'maria.morozova@mail.ru', '+7-916-012-34-56', '2024-02-28', 'premium');

INSERT INTO events (title, description, start_time, end_time, organizer_id, category_id, venue_id, budget, max_participants, status) VALUES
('ИТ-Конференция 2024', 'Ежегодная конференция по информационным технологиям', '2024-05-15 10:00:00', '2024-05-15 18:00:00', 1, 1, 1, 500000.00, 800, 'completed'),
('Стартап-Хакатон', '48-часовой марафон по созданию стартапов', '2024-06-20 09:00:00', '2024-06-22 18:00:00', 1, 3, 2, 300000.00, 200, 'ongoing'),
('Мастер-класс по Python', 'Интенсив по продвинутому Python', '2024-07-10 14:00:00', '2024-07-10 20:00:00', 1, 2, 3, 150000.00, 100, 'registration'),
('Бизнес-Форум', 'Встреча лидеров индустрии', '2024-08-25 09:00:00', '2024-08-27 18:00:00', 2, 1, 4, 800000.00, 400, 'planned'),
('Выставка AI технологий', 'Демонстрация искусственного интеллекта', '2024-09-05 10:00:00', '2024-09-07 18:00:00', 3, 4, 1, 400000.00, 600, 'registration'),
('Тренинг по лидерству', 'Развитие лидерских качеств', '2024-10-12 10:00:00', '2024-10-12 17:00:00', 4, 7, 3, 120000.00, 50, 'planned'),
('Научный Симпозиум', 'Обсуждение инновационных исследований', '2024-11-08 09:00:00', '2024-11-10 18:00:00', 5, 5, 6, 350000.00, 300, 'planned'),
('Фестиваль IT-искусства', 'Творчество в технологиях', '2024-12-01 11:00:00', '2024-12-03 22:00:00', 3, 6, 5, 600000.00, 1500, 'planned');

INSERT INTO registrations (event_id, participant_id, registration_date, payment_status, ticket_type, payment_amount) VALUES
(1, 1, '2024-04-01 10:30:00', 'paid', 'vip', 15000.00),
(1, 2, '2024-04-02 11:15:00', 'paid', 'premium', 10000.00),
(1, 3, '2024-04-03 09:45:00', 'paid', 'standard', 5000.00),
(2, 1, '2024-05-10 14:20:00', 'paid', 'vip', 20000.00),
(2, 4, '2024-05-11 16:10:00', 'pending', 'premium', 15000.00),
(2, 5, '2024-05-12 10:00:00', 'paid', 'vip', 20000.00),
(3, 2, '2024-06-01 12:30:00', 'paid', 'premium', 8000.00),
(3, 6, '2024-06-02 15:45:00', 'pending', 'student', 3000.00),
(4, 3, '2024-07-05 11:20:00', 'paid', 'standard', 12000.00),
(4, 7, '2024-07-06 13:10:00', 'paid', 'premium', 18000.00),
(5, 1, '2024-08-10 09:30:00', 'paid', 'vip', 10000.00),
(5, 8, '2024-08-11 10:15:00', 'paid', 'vip', 10000.00),
(5, 9, '2024-08-12 14:00:00', 'pending', 'standard', 5000.00);

INSERT INTO reviews (event_id, participant_id, rating, comment) VALUES
(1, 1, 5, 'Отличная организация, полезные доклады!'),
(1, 2, 4, 'Хорошо, но не хватало времени для общения'),
(1, 3, 5, 'Лучшая конференция в этом году'),
(2, 1, 4, 'Интересные задачи, устал за 48 часов'),
(2, 5, 5, 'Невероятный опыт, многое узнал');
