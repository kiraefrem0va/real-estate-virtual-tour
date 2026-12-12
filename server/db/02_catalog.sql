BEGIN;
INSERT INTO apartment VALUES ('K-12','Квартира К-12'),('K-27','Квартира К-27') ON CONFLICT DO NOTHING;
INSERT INTO room VALUES ('hall','K-12','Прихожая'),('kitchen','K-12','Кухня-гостиная'),('bedroom','K-12','Спальня'),('bath','K-12','Санузел'),('studio','K-27','Студия') ON CONFLICT DO NOTHING;
-- Старый код studio сохраняется для журналов предыдущей версии К-27.
INSERT INTO room VALUES
 ('hall27','K-27','Прихожая'),('living27','K-27','Кухня-гостиная'),
 ('sleep27','K-27','Спальная зона'),('bath27','K-27','Санузел'),
 ('balcony27','K-27','Балкон') ON CONFLICT DO NOTHING;
INSERT INTO finish VALUES ('light','K-12','Светлая'),('wood','K-12','Дерево'),('dark','K-12','Графит'),('basic','K-27','Мел'),('linen','K-27','Лён'),('mineral','K-27','Камень') ON CONFLICT DO NOTHING;
INSERT INTO manager VALUES ('sales','Отдел продаж') ON CONFLICT DO NOTHING;
UPDATE finish SET title='Мел' WHERE id='basic' AND apartment_id='K-27' AND title='Базовая';
COMMIT;
