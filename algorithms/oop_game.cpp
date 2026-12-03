// game meant to demonstrate basic oop concepts
#include <iostream>
#include <random>
#include <algorithm>

std::mt19937 rng(std::random_device{}());

int randomHealth() {
    return std::uniform_int_distribution<int>(50, 100)(rng);
}

int randomDamage(int min, int max) {
    return std::uniform_int_distribution<int>(min, max)(rng);
}

// abstract base class
class Character {
protected:
    int health;

public:
    Character(int health) : health(health) {}

    virtual void attack(Character& target) = 0;

    void takeDamage(int damage) {
        health = std::max(0, health - damage);
    }

    int getHealth() const {
        return health;
    }

    bool isAlive() const {
        return health > 0;
    }

    virtual ~Character() = default;
};

// player class
class Player : public Character {
public:
    Player() : Character(randomHealth()) {}

    void attack(Character& target) override {
        int choice;

        std::cout << "\nChoose your attack:\n";
        std::cout << "1) light attack (5-15 damage)\n";
        std::cout << "2) heavy attack (15-30 damage)\n";
        std::cout << "3) special attack (10-40 damage)\n";
        std::cout << ">:";

        std::cin >> choice;

        int damage;

        switch (choice) {
            case 1:
                damage = randomDamage(5, 15);
                break;
            case 2:
                damage = randomDamage(15, 30);
                break;
            case 3:
                damage = randomDamage(10, 40);
                break;
            default:
                std::cout << "Invalid choice! You lose your turn.\n";
                return;
        }

        std::cout << "\nYou deal " << damage << " damage!\n";
        target.takeDamage(damage);
    }
};

// enemy class
class Enemy : public Character {
public:
    Enemy() : Character(randomHealth()) {}

    void attack(Character& target) override {
        int damage = randomDamage(5, 25);

        std::cout << "\nThe enemy attacks!\n";
        std::cout << "You take " << damage << " damage!\n";

        target.takeDamage(damage);
    }
};

// Game loop
int main() {
    Player player;
    Enemy enemy;

    std::cout << "===== Battle =====\n";
    std::cout << "Your health: " << player.getHealth() << '\n';
    std::cout << "Enemy health: " << enemy.getHealth() << '\n';

    while (player.isAlive() && enemy.isAlive()) {

        player.attack(enemy);

        if (!enemy.isAlive()) {
            break;
        }

        enemy.attack(player);

        std::cout << "\033[2J\033[H";
        std::cout << "Your health: " << player.getHealth() << '\n';
        std::cout << "Enemy health: " << enemy.getHealth() << '\n';
    }

    std::cout << "\n======== Result ========\n";

    if (player.isAlive()) {
        std::cout << "you WIN!\n";
    } else {
        std::cout << "you lose:(\n";
    }

    return 0;
}
