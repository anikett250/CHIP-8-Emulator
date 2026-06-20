#include <iostream>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

int secondhex;
int firsthex;
int thirdhex;

const uint8_t FONTSET[80] =
    {
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

class Chip8
{

public:
    uint8_t registers[16]{};
    uint8_t memory[4096]{};
    uint16_t index{};
    uint16_t pc = 0x200;
    uint16_t stack[16]{};
    uint8_t sp{};
    uint8_t delayTimer{};
    uint8_t soundTimer{};
    uint8_t keypad[16]{};
    uint32_t video[64 * 32]{};
    uint16_t opcode{};
    void loadRom();
    void Cycle();
    void Extract();
    void Instruction();
    void Input();
};

int main()
{

    Chip8 chip8;
    chip8.loadRom();

    sf::RenderWindow window(
        sf::VideoMode({640, 320}),
        "CHIP-8 Emulator");

    window.setFramerateLimit(700);

    while (window.isOpen())
    {
        sf::Event event;
        chip8.Input();
        chip8.Cycle();
        chip8.Instruction();
        window.clear();

        sf::RectangleShape pixel(sf::Vector2f(10.f, 10.f));

        for (int entry = 0; entry < 64 * 32; entry++)
        {
            if (chip8.video[entry] == 1)
            {
                int x = entry % 64;
                int y = entry / 64;

                pixel.setPosition(sf::Vector2f(x * 10.f, y * 10.f));
                window.draw(pixel);
            }
        }

        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window.close();
            }
        }
        window.display();
    }
}

void Chip8::loadRom()
{
    std::string filename = "pong.ch8";
    std::ifstream file(filename, std::ios::in | std::ios::binary);

    if (file.is_open())
    {
        // Get file size
        file.seekg(0, std::ios::end);
        int fileSize = file.tellg();
        file.seekg(0, std::ios::beg);

        // Read into buffer
        std::vector<char> buffer(fileSize);
        file.read(buffer.data(), fileSize);
        for (int i = 0; i < buffer.size(); i++)
        {
            memory[0x200 + i] = buffer[i];
        }
        file.close();
    }
    for (int i = 0; i < 80; i++)
    {
        memory[0x50 + i] = FONTSET[i];
    }
}

void Chip8::Cycle()
{
    int firstbyte = (memory[pc] << 8);
    opcode = firstbyte + memory[pc + 1];

    pc += 2;
}

void Chip8::Extract()
{
    firsthex = (opcode >> 12);
    secondhex = (opcode >> 8) & 0x0F;
    thirdhex = opcode & 0x00FF;
}

void Chip8::Instruction()
{
    uint8_t nn = opcode & 0x00FF;
    uint16_t nnn = opcode & 0x0FFF;
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t Vy = (opcode & 0x00F0) >> 4;
    uint8_t byte = opcode & 0x00FFu;
    if (opcode == 0x00E0)
    {
        for (int i = 0; i < 64 * 32; i++)
        {
            video[i] = 0;
        }
    }
    if ((opcode & 0xF00F) == 0x5000)
    {
        if (registers[Vx] == registers[Vy])
        {
            pc += 2;
        }
    }
    if ((opcode & 0xF00F) == 0x8000)
    {
        registers[Vx] = registers[Vy];
    }
    if ((opcode & 0xF00F) == 0x8001)
    {
        registers[Vx] = registers[Vx] | registers[Vy];
    }
    if ((opcode & 0xF00F) == 0x8002)
    {
        registers[Vx] = registers[Vx] & registers[Vy];
    }
    if ((opcode & 0xF00F) == 0x8003)
    {
        registers[Vx] = registers[Vx] ^ registers[Vy];
    }
    if ((opcode & 0xF00F) == 0x8004)
    {
        int sum = registers[Vx] + registers[Vy];
        if (sum > 255)
        {
            registers[0xF] = 1;
        }
        else
        {
            registers[0xF] = 0;
        }
        registers[Vx] = sum;
    }
    if ((opcode & 0xF00F) == 0x8005)
    {
        if (registers[Vx] >= registers[Vy])
        {
            registers[0xF] = 1;
        }
        else if (registers[Vx] < registers[Vy])
        {
            registers[0xF] = 0;
        }
        registers[Vx] = registers[Vx] - registers[Vy];
    }
    if ((opcode & 0xF00F) == 0x9000)
    {
        if (registers[Vx] != registers[Vy])
        {
            pc += 2;
        }
    }
    if ((opcode & 0xF0FF) == 0xF01E)
    {
        index += registers[Vx];
    }
    if ((opcode & 0xF000) == 0xD000)
    {
        uint8_t height = opcode & 0x000F;

        registers[0xF] = 0;

        for (int row = 0; row < height; row++)
        {
            uint8_t spriteByte = memory[index + row];

            for (int bit = 0; bit < 8; bit++)
            {
                if ((spriteByte & (0x80 >> bit)) != 0)
                {
                    int screenX = registers[Vx] + bit;
                    int screenY = registers[Vy] + row;
                    screenX %= 64;
                    screenY %= 32;
                    int videoindex = screenY * 64 + screenX;

                    if (video[videoindex] == 1)
                    {
                        registers[0xF] = 1;
                    }

                    video[videoindex] ^= 1;
                }
            }
        }
    }
    if (opcode == 0x00EE)
    {
        sp--;
        pc = stack[sp];
    }
    if ((opcode & 0xF000) == 0x1000)
    {
        pc = nnn;
    }
    if ((opcode & 0xF000) == 0x6000)
    {
        registers[Vx] = nn;
    }
    if ((opcode & 0xF000) == 0x7000)
    {
        registers[Vx] += nn;
    }
    if ((opcode & 0xF000) == 0xA000)
    {
        index = nnn;
    }

    if ((opcode & 0xF000) == 0x3000)
    {
        if (registers[Vx] == byte)
            pc += 2;
    }
    if ((opcode & 0xF000) == 0x4000)
    {
        if (registers[Vx] != byte)
        {
            pc += 2;
        }
    }
    if ((opcode & 0xF000) == 0x2000)
    {
        stack[sp] = pc;
        sp++;
        pc = nnn;
    }
    if ((opcode & 0xF00F) == 0x8006)
    {
        registers[0xF] = registers[Vx] & 0x1;
        registers[Vx] >>= 1;
    }
    if ((opcode & 0xF00F) == 0x8007)
    {
        registers[0xF] = registers[Vy] >= registers[Vx];
        registers[Vx] = registers[Vy] - registers[Vx];
    }
    if ((opcode & 0xF00F) == 0x800E)
    {
        registers[0xF] = (registers[Vx] & 0x80) >> 7;
        registers[Vx] <<= 1;
    }
    if ((opcode & 0xF0FF) == 0xE09E)
    {
        if (keypad[registers[Vx]])
        {
            pc += 2;
        }
    }
    if ((opcode & 0xF0FF) == 0xE0A1)
    {
        if (!keypad[registers[Vx]])
        {
            pc += 2;
        }
    }
    if ((opcode & 0xF0FF) == 0xF007)
    {
        registers[Vx] = delayTimer;
    }
    if ((opcode & 0xF0FF) == 0xF015)
    {
        delayTimer = registers[Vx];
    }
    if ((opcode & 0xF000) == 0x0000)
    {
    }
    if ((opcode & 0xF000) == 0xB000)
    {
        pc = nnn + registers[0];
    }
    if ((opcode & 0xF000) == 0xC000)
    {
        registers[Vx] = (rand() % 256) & nn;
    }
    if ((opcode & 0xF0FF) == 0xF00A)
    {
        bool keyPressed = false;

        for (int i = 0; i < 16; i++)
        {
            if (keypad[i])
            {
                registers[Vx] = i;
                keyPressed = true;
                break;
            }
        }

        if (!keyPressed)
        {
            pc -= 2;
        }
    }
    if ((opcode & 0xF0FF) == 0xF018)
    {
        soundTimer = registers[Vx];
    }
    if ((opcode & 0xF0FF) == 0xF029)
    {
        index = 0x50 + (registers[Vx] * 5);
    }
    if ((opcode & 0xF0FF) == 0xF033)
    {
        memory[index] = registers[Vx] / 100;
        memory[index + 1] = (registers[Vx] / 10) % 10;
        memory[index + 2] = registers[Vx] % 10;
    }
    if ((opcode & 0xF0FF) == 0xF055)
    {
        for (int i = 0; i <= Vx; i++)
        {
            memory[index + i] = registers[i];
        }
    }
    if ((opcode & 0xF0FF) == 0xF065)
    {
        for (int i = 0; i <= Vx; i++)
        {
            registers[i] = memory[index + i];
        }
    }
    if (delayTimer > 0)
    {
        delayTimer--;
    }
}
void Chip8::Input()
{
    keypad[1] = 0;
    keypad[4] = 0;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
    {
        keypad[1] = 1;
    }

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
    {
        keypad[4] = 1;
    }

    keypad[0xC] = 0;
    keypad[0xD] = 0;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::J))
    {
        keypad[0xC] = 1;
    }

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::L))
    {
        keypad[0xD] = 1;
    }
}