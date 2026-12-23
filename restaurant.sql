-- База данных «Ресторан» для курсового проекта
-- 1) В pgAdmin создайте базу restaurant: Databases -> Create -> Database...
-- 2) Откройте Query Tool для базы restaurant, вставьте этот скрипт и нажмите Execute (F5)

CREATE TABLE ingredients (
    id SERIAL PRIMARY KEY,
    name VARCHAR(50) NOT NULL UNIQUE,
    unit VARCHAR(10) NOT NULL,
    price NUMERIC(10,2) NOT NULL,
    stock NUMERIC(10,3) NOT NULL DEFAULT 0,
    min_stock NUMERIC(10,3) NOT NULL DEFAULT 0
);

CREATE TABLE dishes (
    id SERIAL PRIMARY KEY,
    name VARCHAR(50) NOT NULL UNIQUE,
    category VARCHAR(30) NOT NULL,
    price NUMERIC(10,2) NOT NULL
);

CREATE TABLE recipes (
    dish_id INTEGER NOT NULL REFERENCES dishes(id) ON DELETE CASCADE,
    ingredient_id INTEGER NOT NULL REFERENCES ingredients(id),
    quantity NUMERIC(10,3) NOT NULL,
    PRIMARY KEY (dish_id, ingredient_id)
);

CREATE TABLE orders (
    id SERIAL PRIMARY KEY,
    created_at TIMESTAMP NOT NULL DEFAULT now(),
    table_no INTEGER NOT NULL,
    status VARCHAR(10) NOT NULL DEFAULT 'открыт'
);

CREATE TABLE order_items (
    id SERIAL PRIMARY KEY,
    order_id INTEGER NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    dish_id INTEGER NOT NULL REFERENCES dishes(id),
    qty INTEGER NOT NULL,
    price NUMERIC(10,2) NOT NULL
);

-- себестоимость блюда = сумма (расход ингредиента * цена ингредиента)
CREATE VIEW dish_cost AS
SELECT d.id, d.name, d.category, d.price,
       COALESCE(SUM(r.quantity * i.price), 0) AS cost
FROM dishes d
LEFT JOIN recipes r ON r.dish_id = d.id
LEFT JOIN ingredients i ON i.id = r.ingredient_id
GROUP BY d.id;

INSERT INTO ingredients(name, unit, price, stock, min_stock)
VALUES ('Говядина', 'кг', 750, 20, 5),
       ('Куриное филе', 'кг', 420, 25, 5),
       ('Картофель', 'кг', 45, 50, 10),
       ('Помидоры', 'кг', 220, 15, 3),
       ('Огурцы', 'кг', 180, 12, 3),
       ('Сыр твёрдый', 'кг', 900, 8, 2),
       ('Мука', 'кг', 55, 30, 5),
       ('Молоко', 'л', 85, 20, 5),
       ('Яйцо', 'шт', 12, 200, 30),
       ('Булочка', 'шт', 25, 80, 20),
       ('Салат айсберг', 'кг', 350, 0.8, 1),
       ('Кофе зерновой', 'кг', 1800, 3, 1),
       ('Чай листовой', 'кг', 1200, 2, 0.5),
       ('Сахар', 'кг', 70, 10, 2),
       ('Масло растительное', 'л', 160, 10, 2),
       ('Свёкла', 'кг', 40, 15, 3),
       ('Капуста', 'кг', 35, 15, 3),
       ('Сметана', 'кг', 260, 6, 2);

INSERT INTO dishes(name, category, price)
VALUES ('Борщ', 'Супы', 320),
       ('Куриный суп', 'Супы', 270),
       ('Стейк из говядины', 'Горячее', 890),
       ('Куриная грудка', 'Горячее', 450),
       ('Бургер', 'Горячее', 490),
       ('Греческий салат', 'Салаты', 380),
       ('Цезарь с курицей', 'Салаты', 420),
       ('Блины со сметаной', 'Десерты', 230),
       ('Картофель фри', 'Гарниры', 190),
       ('Американо', 'Напитки', 160),
       ('Капучино', 'Напитки', 210),
       ('Чай чёрный', 'Напитки', 120);

INSERT INTO recipes(dish_id, ingredient_id, quantity)
VALUES (1, 1, 0.08),
       (1, 16, 0.1),
       (1, 17, 0.08),
       (1, 3, 0.08),
       (1, 18, 0.03),
       (2, 2, 0.08),
       (2, 3, 0.08),
       (2, 9, 1),
       (3, 1, 0.25),
       (3, 15, 0.02),
       (3, 3, 0.15),
       (4, 2, 0.2),
       (4, 15, 0.02),
       (4, 3, 0.15),
       (5, 1, 0.15),
       (5, 10, 1),
       (5, 6, 0.03),
       (5, 4, 0.04),
       (5, 11, 0.02),
       (6, 4, 0.1),
       (6, 5, 0.08),
       (6, 6, 0.05),
       (6, 15, 0.02),
       (6, 11, 0.03),
       (7, 2, 0.1),
       (7, 11, 0.08),
       (7, 6, 0.03),
       (7, 9, 1),
       (8, 7, 0.08),
       (8, 8, 0.15),
       (8, 9, 1),
       (8, 14, 0.02),
       (8, 18, 0.04),
       (9, 3, 0.2),
       (9, 15, 0.05),
       (10, 12, 0.018),
       (10, 14, 0.01),
       (11, 12, 0.018),
       (11, 8, 0.15),
       (11, 14, 0.01),
       (12, 13, 0.005),
       (12, 14, 0.01);

-- 10 оплаченных заказов за 11–20 декабря 2026
INSERT INTO orders(created_at, table_no, status)
VALUES ('2026-12-11 12:40', 3, 'оплачен'),
       ('2026-12-12 13:15', 5, 'оплачен'),
       ('2026-12-13 19:20', 1, 'оплачен'),
       ('2026-12-14 14:05', 7, 'оплачен'),
       ('2026-12-15 18:30', 2, 'оплачен'),
       ('2026-12-16 12:10', 4, 'оплачен'),
       ('2026-12-17 20:00', 6, 'оплачен'),
       ('2026-12-18 13:45', 8, 'оплачен'),
       ('2026-12-19 15:20', 3, 'оплачен'),
       ('2026-12-20 19:10', 5, 'оплачен');

INSERT INTO order_items(order_id, dish_id, qty, price)
VALUES (1, 1, 2, 320),
       (1, 3, 1, 890),
       (1, 11, 2, 210),
       (2, 5, 2, 490),
       (2, 9, 2, 190),
       (2, 10, 2, 160),
       (3, 7, 1, 420),
       (3, 4, 1, 450),
       (3, 12, 2, 120),
       (4, 2, 3, 270),
       (4, 8, 2, 230),
       (5, 3, 2, 890),
       (5, 6, 2, 380),
       (5, 11, 2, 210),
       (6, 1, 1, 320),
       (6, 5, 1, 490),
       (6, 12, 1, 120),
       (7, 3, 1, 890),
       (7, 7, 2, 420),
       (7, 10, 3, 160),
       (8, 4, 2, 450),
       (8, 9, 2, 190),
       (8, 11, 1, 210),
       (9, 8, 3, 230),
       (9, 11, 3, 210),
       (10, 5, 3, 490),
       (10, 6, 1, 380),
       (10, 12, 2, 120);
