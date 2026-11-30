#pragma once
#include <iostream>
#include <cstdlib>
#include <stdexcept>
#include <conio.h>
#include <windows.h>
#include <vector>
#include <utility>

#include "Func.h"
#include "List.h"

enum Sex
{
    Male, Female
};

namespace func
{
    const int dx[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };
    const int dy[8] = { -1,  0,  1,-1, 1,-1, 0, 1 };

    bool inside(int x, int y, int side)
    {
        return x >= 0 && y >= 0 &&
            x < side && y < side;
    }

    void randomMove(int* x, int* y, int side)
    {
        int direction;
        int nx, ny;

        do
        {
            direction = std::rand() % 8;
            nx = *x + dx[direction];
            ny = *y + dy[direction];
        } while (!inside(nx, ny, side));

        *x = nx;
        *y = ny;
    }

    void rabbitMove(int* x, int* y, int side)
    {
        int direction = std::rand() % 9;

        if (direction == 0)
            return;

        direction--;

        int nx = *x + dx[direction];
        int ny = *y + dy[direction];

        if (inside(nx, ny, side))
        {
            *x = nx;
            *y = ny;
        }
    }

    void chase(int* x, int* y, int targetX, int targetY)
    {
        *x = targetX;
        *y = targetY;
    }

    bool adjacent(int x1, int y1, int x2, int y2)
    {
        return (std::abs(x1 - x2) <= 1 &&
            std::abs(y1 - y2) <= 1 &&
            (x1 != x2 || y1 != y2));
    }
}

class IPrintable
{
public:
    virtual void print() const = 0;
    virtual ~IPrintable() = default;
};

class Rabbit : public IPrintable
{
    int x, y;

public:
    Rabbit(int x, int y) : x(x), y(y) {}

    int getX() const { return x; }
    int getY() const { return y; }

    void move(int side)
    {
        func::rabbitMove(&x, &y, side);
    }

    void multiply(List<Rabbit*>* rabbits, int side)
    {
        if (std::rand() % 5 == 0)
        {
            int nx = x, ny = y;
            func::randomMove(&nx, &ny, side);

            rabbits->push_back(new Rabbit(nx, ny));
        }
    }

    void print() const override
    {
        SetColor(LightGreen, Black);
        std::cout << "r";
    }
};

class Wolf : public IPrintable
{
protected:
    int x, y;
    int score = 10;
    Sex sex;

public:
    Wolf(Sex sex, int x, int y)
        : sex(sex), x(x), y(y) {
    }

    int getX() const { return x; }
    int getY() const { return y; }
    int getScore() const { return score; }

    void move(int side)
    {
        func::randomMove(&x, &y, side);
    }

    void chase(int targetX, int targetY)
    {
        func::chase(&x, &y, targetX, targetY);
    }

    void eat(List<Rabbit*>* rabbits, size_t ind)
    {
        delete (*rabbits)[ind];
        rabbits->remove(ind);
        score += 10;
    }

    void noEat()
    {
        score--;
    }

    int eatAll(List<Rabbit*>* rabbits)
    {
        int eaten = 0;

        size_t i = 0;

        while (i < rabbits->getSize())
        {
            Rabbit* rabbit = (*rabbits)[i];

            if (rabbit->getX() == x &&
                rabbit->getY() == y)
            {
                eat(rabbits, i);
                eaten++;
            }
            else
            {
                i++;
            }
        }

        return eaten;
    }

    size_t findNearbyRabbit(List<Rabbit*>* rabbits) const
    {
        for (size_t i = 0; i < rabbits->getSize(); i++)
        {
            Rabbit* rabbit = (*rabbits)[i];

            if (func::adjacent(
                x, y, rabbit->getX(), rabbit->getY()))
            {
                return i;
            }
        }

        return rabbits->getSize();
    }

    void hunt(List<Rabbit*>* rabbits, int side)
    {
        int eaten = eatAll(rabbits);

        if (eaten == 0)
        {
            size_t ind = findNearbyRabbit(rabbits);

            if (ind != rabbits->getSize())
            {
                Rabbit* target = (*rabbits)[ind];

                chase(target->getX(), target->getY());

                eaten = eatAll(rabbits);
            }
            else
            {
                move(side);

                eaten = eatAll(rabbits);
            }
        }

        if (eaten == 0)
            noEat();
    }

    void print() const override
    {
        std::cout << "W";
    }
};

class FemaleWolf : public Wolf
{
public:
    FemaleWolf(int x, int y)
        : Wolf(Female, x, y) {
    }

    void print() const override
    {
        SetColor(LightRed, Black);
        Wolf::print();
    }
};

class MaleWolf : public Wolf
{
public:
    MaleWolf(int x, int y)
        : Wolf(Male, x, y) {
    }

    void print() const override
    {
        SetColor(LightBlue, Black);
        Wolf::print();
    }

    size_t findNearbyFemale(
        List<FemaleWolf*>* females) const
    {
        for (size_t i = 0; i < females->getSize(); i++)
        {
            FemaleWolf* female = (*females)[i];

            if (func::adjacent(
                x, y, female->getX(), female->getY()))
            {
                return i;
            }
        }

        return females->getSize();
    }
};

class Island
{
    int side;

    List<Rabbit*> rabbits;
    List<MaleWolf*> males;
    List<FemaleWolf*> females;

    void reproduce(int x, int y)
    {
        if (std::rand() % 2 == 0)
            males.push_back(new MaleWolf(x, y));
        else
            females.push_back(new FemaleWolf(x, y));
    }

    void updateFemale(FemaleWolf* wolf)
    {
        wolf->hunt(&rabbits, side);
    }

    void updateMale(MaleWolf* wolf)
    {
        if (rabbits.getSize() > 0)
        {
            wolf->hunt(&rabbits, side);
            return;
        }


        for (size_t i = 0; i < females.getSize(); i++)
        {
            FemaleWolf* female = females[i];

            if (female->getX() == wolf->getX() &&
                female->getY() == wolf->getY())
            {
                reproduce(wolf->getX(), wolf->getY());
                return;
            }
        }

        size_t ind = wolf->findNearbyFemale(&females);

        if (ind != females.getSize())
        {
            FemaleWolf* female = females[ind];

            wolf->chase(female->getX(), female->getY());

            reproduce(wolf->getX(), wolf->getY());
        }
        else
        {
            wolf->move(side);
        }
    }

public:
    Island(int size = 20, int rab = 10, int male = 10, int fem = 10) : side(size)
    {
        if (size < 2 || rab + male + fem > size * size)
            throw std::invalid_argument("Wrong island size");

        std::vector<bool> occupied(size * size, false);

        auto getPosition = [&]()
            {
                int x, y;

                do
                {
                    x = std::rand() % side;
                    y = std::rand() % side;
                } while (occupied[y * side + x]);

                occupied[y * side + x] = true;

                return std::pair<int, int>(x, y);
            };

        for (int i = 0; i < rab; i++)
        {
            auto position = getPosition();
            rabbits.push_back(new Rabbit(position.first, position.second));
        }

        for (int i = 0; i < male; i++)
        {
            auto position = getPosition();
            males.push_back(new MaleWolf(position.first, position.second));
        }

        for (int i = 0; i < fem; i++)
        {
            auto position = getPosition();
            females.push_back(new FemaleWolf(position.first, position.second));
        }
    }

    ~Island()
    {
        for (size_t i = 0; i < rabbits.getSize(); i++)
            delete rabbits[i];

        for (size_t i = 0; i < males.getSize(); i++)
            delete males[i];

        for (size_t i = 0; i < females.getSize(); i++)
            delete females[i];
    }

    void print(size_t time) const
    {
        for (int y = 0; y < side; y++)
        {
            for (int x = 0; x < side; x++)
            {
                SetColor(LightGray, Black);
                std::cout << "C ";
            }
            std::cout << '\n';
        }

        for (size_t i = 0; i < rabbits.getSize(); i++)
        {
            SetCursor(rabbits[i]->getX() * 2,
                rabbits[i]->getY());
            rabbits[i]->print();
        }

        for (size_t i = 0; i < males.getSize(); i++)
        {
            SetCursor(males[i]->getX() * 2,
                males[i]->getY());
            males[i]->print();
        }

        for (size_t i = 0; i < females.getSize(); i++)
        {
            SetCursor(females[i]->getX() * 2,
                females[i]->getY());
            females[i]->print();
        }

        SetColor(White, Black);

        SetCursor(side * 2 + 5, 0);
        std::cout << "       Rabbits: "
            << rabbits.getSize() << "  ";

        SetCursor(side * 2 + 5, 1);
        std::cout << "   Male Wolves: "
            << males.getSize() << "  ";

        SetCursor(side * 2 + 5, 2);
        std::cout << "    Fem Wolves: "
            << females.getSize() << "  ";

        SetCursor(side * 2 + 5, 3);
        std::cout << "Time simulated: "
            << time << "s";

        SetCursor(0, side + 5);
    }

    void simulate()
    {
        system("cls");

        size_t time = 0;

        while (true)
        {
            if (_kbhit() && _getch() == ' ')
                break;

            SetCursor(0, 0);
            print(time++);

            if (rabbits.getSize() == 0 &&
                males.getSize() == 0 &&
                females.getSize() == 0)
                break;

            size_t rabbitCount = rabbits.getSize();

            for (size_t i = 0; i < rabbitCount; i++)
            {
                rabbits[i]->move(side);
                rabbits[i]->multiply(&rabbits, side);
            }

            size_t femaleCount = females.getSize();

            size_t i = 0;

            while (i < femaleCount)
            {
                FemaleWolf* wolf = females[i];

                updateFemale(wolf);

                if (wolf->getScore() <= 0)
                {
                    delete wolf;
                    females.remove(i);
                    femaleCount--;
                }
                else
                {
                    i++;
                }
            }

            size_t maleCount = males.getSize();

            i = 0;

            while (i < maleCount)
            {
                MaleWolf* wolf = males[i];

                updateMale(wolf);

                if (wolf->getScore() <= 0)
                {
                    delete wolf;
                    males.remove(i);
                    maleCount--;
                }
                else
                {
                    i++;
                }
            }

            Sleep(1000);
        }
    }
};