#include "GameObject.h"

GameObject::GameObject(float initX, float initY, int initHp)
    : x(initX), y(initY), hp(initHp), alive(true) {
}

GameObject::~GameObject() {}

bool GameObject::isAlive() const { return alive; }

void GameObject::takeDamage(int damage) {
    hp -= damage;
    if (hp <= 0) {
        alive = false;
    }
}

RECT GameObject::getCollisionRect() const {
    RECT rect;
    rect.left = (LONG)x - 15;
    rect.top = (LONG)y - 15;
    rect.right = (LONG)x + 15;
    rect.bottom = (LONG)y + 15;
    return rect;
}
