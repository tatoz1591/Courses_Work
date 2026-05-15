#include "Player.h"

void Player::load()
{
    walk.resize(4);
    jump.resize(6);

    walk[0].loadFromFile("assets/images/player/walk1.png");
    walk[1].loadFromFile("assets/images/player/walk2.png");
    walk[2].loadFromFile("assets/images/player/walk3.png");
    walk[3].loadFromFile("assets/images/player/walk4.png");

    jump[0].loadFromFile("assets/images/player/jump1.png");
    jump[1].loadFromFile("assets/images/player/jump2.png");
    jump[2].loadFromFile("assets/images/player/jump3.png");
    jump[3].loadFromFile("assets/images/player/jump4.png");
    jump[4].loadFromFile("assets/images/player/jump5.png");
    jump[5].loadFromFile("assets/images/player/jump6.png");

    sprite.setTexture(walk[0]);

    // ВАЖНО:
    // origin снизу по центру
    sf::Vector2u size = walk[0].getSize();
    sprite.setOrigin(size.x / 2.f, size.y);

    sprite.setScale(3.f, 3.f);
    sprite.setPosition(posX, posY);
}

void Player::update(float dt, const std::vector<Platform>& platforms)
{
    moving = false;

    // =========================
    // ДВИЖЕНИЕ
    // =========================

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
    {
        posX += speed * dt;
        moving = true;
        right = true;
    }

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
    {
        posX -= speed * dt;
        moving = true;
        right = false;
    }

    // =========================
    // ПРЫЖОК
    // =========================

    if ((sf::Keyboard::isKeyPressed(sf::Keyboard::Space) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::W)) && !inAir && !jumpPressed)
    {
        velocityY = jumpForce;
        inAir = true;
        jumpPressed = true;
    }

    // Отпустили кнопку - можно прыгнуть снова
    if (!sf::Keyboard::isKeyPressed(sf::Keyboard::Space) &&
        !sf::Keyboard::isKeyPressed(sf::Keyboard::W))
    {
        jumpPressed = false;
    }

    // =========================
    // ГРАВИТАЦИЯ
    // =========================

    velocityY += gravity * dt;
    posY += velocityY * dt;

    // =========================
    // ОБНОВЛЯЕМ ПОЗИЦИЮ СПРАЙТА
    // ДО КОЛЛИЗИИ
    // =========================

    sprite.setPosition(posX, posY);

    // =========================
    // КОЛЛИЗИЯ - УЛУЧШЕННАЯ СИСТЕМА
    // =========================

    inAir = true;

    sf::FloatRect playerBounds = sprite.getGlobalBounds();

    for (const auto& p : platforms)
    {
        sf::FloatRect platBounds = p.getBounds();

        if (playerBounds.intersects(platBounds))
        {
            // ✅ ПРИЗЕМЛЕНИЕ СВЕРХУ: котик падал вниз на платформу
            if (velocityY > 0)
            {
                // Проверяем что котик приходит сверху
                float prevY = posY - velocityY * dt;
                if (prevY + 5.f <= platBounds.top)  // Был выше платформы ДО коллизии
                {
                    // 🎯 ПРАВИЛЬНАЯ ПОЗИЦИЯ на платформе
                    // Поскольку origin внизу спрайта, posY устанавливаем на верх платформы
                    posY = platBounds.top;

                    velocityY = 0.f;
                    inAir = false;

                    sprite.setPosition(posX, posY);
                    playerBounds = sprite.getGlobalBounds();
                    continue;
                }
            }

            // ❌ БОКОВЫЕ КОЛЛИЗИИ - НЕ ПРОХОДИМ СКВОЗЬ ПЛАТФОРМУ

            // Вычисляем перекрытие с каждой стороны
            float overlapLeft = playerBounds.left + playerBounds.width - platBounds.left;
            float overlapRight = platBounds.left + platBounds.width - playerBounds.left;
            float overlapTop = playerBounds.top + playerBounds.height - platBounds.top;
            float overlapBottom = platBounds.top + platBounds.height - playerBounds.top;

            // Находим минимальное перекрытие - туда и толкаем котика
            float minOverlap = std::min({ overlapLeft, overlapRight, overlapTop, overlapBottom });

            // ➡️ БОКОВАЯ КОЛЛИЗИЯ СПРАВА (платформа справа от котика)
            if (minOverlap == overlapRight && overlapRight < 50.f)
            {
                posX -= overlapRight + 1.f;
            }
            // ⬅️ БОКОВАЯ КОЛЛИЗИЯ СЛЕВА (платформа слева от котика)
            else if (minOverlap == overlapLeft && overlapLeft < 50.f)
            {
                posX += overlapLeft + 1.f;
            }
            // ⬇️ СТОЛКНОВЕНИЕ СВЕРХУ (котик под платформой)
            else if (minOverlap == overlapBottom && overlapBottom < 50.f && velocityY < 0)
            {
                posY += overlapBottom + 1.f;
                velocityY = 0.f;
            }

            sprite.setPosition(posX, posY);
        }
    }

    // =========================
    // АНИМАЦИИ
    // =========================

    if (moving && !inAir)
    {
        animTimer += dt;

        if (animTimer >= 0.15f)
        {
            animTimer = 0.f;
            frame += walkDirection;

            // Пинг-понг анимация ходьбы
            if (frame >= (int)walk.size() - 1)
                walkDirection = -1;
            else if (frame <= 0)
                walkDirection = 1;
        }

        sprite.setTexture(walk[frame]);
    }
    else if (inAir)
    {
        // Анимация прыжка синхронизирована с физикой
        if (velocityY < -100.f)
            sprite.setTexture(jump[0]);  // взлёт вверх активный
        else if (velocityY < -50.f)
            sprite.setTexture(jump[1]);  // взлёт замедляется
        else if (velocityY < 50.f)
            sprite.setTexture(jump[3]);  // ⭐ пик прыжка (нулевая скорость)
        else if (velocityY < 200.f)
            sprite.setTexture(jump[4]);  // начало падения
        else
            sprite.setTexture(jump[5]);  // быстрое падение
    }
    else
    {
        sprite.setTexture(walk[0]);
        frame = 0;
        walkDirection = 1;
    }

    // =========================
    // ОТРАЖЕНИЕ
    // =========================

    if (right)
        sprite.setScale(3.f, 3.f);
    else
        sprite.setScale(-3.f, 3.f);

    sprite.setPosition(posX, posY);
}

void Player::draw(sf::RenderWindow& window)
{
    window.draw(sprite);
}
