#include <SDL2/SDL.h>
#include <iostream>
#include <cstdlib>
#include <ctime>

// Constants for screen dimensions
const int SCREEN_WIDTH = 600;
const int SCREEN_HEIGHT = 600;

// Maze dimensions
const int CELL_SIZE = 30;
const int MAZE_WIDTH = SCREEN_WIDTH / CELL_SIZE;
const int MAZE_HEIGHT = SCREEN_HEIGHT / CELL_SIZE;

// Direction vectors (Up, Down, Left, Right)
const int DIRECTION_COUNT = 4;
const int DX[DIRECTION_COUNT] = { 0, 0, -1, 1 };
const int DY[DIRECTION_COUNT] = { -1, 1, 0, 0 };

// Custom stack implementation
struct StackNode
{
    int x, y;
    StackNode* next;
    StackNode(int x, int y, StackNode* next = nullptr) : x(x), y(y), next(next) {}
};

class Stack
{
private:
    StackNode* top;

public:
    Stack() : top(nullptr) {}
    ~Stack()
    {
        while (!isEmpty())
            pop();
    }

    void push(int x, int y)
    {
        top = new StackNode(x, y, top);
    }

    void pop()
    {
        if (top)
        {
            StackNode* temp = top;
            top = top->next;
            delete temp;
        }
    }

    bool isEmpty() const
    {
        return top == nullptr;
    }

    void peek(int& x, int& y) const
    {
        if (top)
        {
            x = top->x;
            y = top->y;
        }
    }
};

// Custom queue implementation
struct QueueNode
{
    int x, y, px, py;
    QueueNode* next;
    QueueNode(int x, int y, int px, int py, QueueNode* next = nullptr) : x(x), y(y), px(px), py(py), next(next) {}
};

class Queue
{
private:
    QueueNode* front;
    QueueNode* rear;

public:
    Queue() : front(nullptr), rear(nullptr) {}
    ~Queue()
    {
        while (!isEmpty())
            dequeue();
    }

    void enqueue(int x, int y, int px, int py)
    {
        QueueNode* newNode = new QueueNode(x, y, px, py);
        if (rear)
        {
            rear->next = newNode;
            rear = newNode;
        }
        else
        {
            front = rear = newNode;
        }
    }

    void dequeue()
    {
        if (front)
        {
            QueueNode* temp = front;
            front = front->next;
            if (!front)
                rear = nullptr;
            delete temp;
        }
    }

    bool isEmpty() const
    {
        return front == nullptr;
    }

    void peek(int& x, int& y, int& px, int& py) const
    {
        if (front)
        {
            x = front->x;
            y = front->y;
            px = front->px;
            py = front->py;
        }
    }
};

// Cell structure for maze
struct Cell
{
    bool visited;
    bool walls[4]; // Top, Bottom, Left, Right
    Cell() : visited(false)
    {
        for (int i = 0; i < 4; i++)
            walls[i] = true;
    }
};

// Maze grid
Cell maze[MAZE_WIDTH][MAZE_HEIGHT];

// SDL Variables
SDL_Window* window = nullptr;
SDL_Renderer* renderer = nullptr;

// Start and end points
int startX = 0, startY = 0;
int endX = MAZE_WIDTH - 1, endY = MAZE_HEIGHT - 1;

// Initialize SDL
bool initSDL()
{
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }

    window = SDL_CreateWindow("Maze Generator and Solver",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (!window)
    {
        std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer)
    {
        std::cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    return true;
}

// Destroy SDL
void closeSDL()
{
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

// Draw maze
void drawMaze()
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    for (int x = 0; x < MAZE_WIDTH; x++)
    {
        for (int y = 0; y < MAZE_HEIGHT; y++)
        {
            int startX = x * CELL_SIZE;
            int startY = y * CELL_SIZE;

            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

            if (maze[x][y].walls[0]) // Top
                SDL_RenderDrawLine(renderer, startX, startY, startX + CELL_SIZE, startY);
            if (maze[x][y].walls[1]) // Bottom
                SDL_RenderDrawLine(renderer, startX, startY + CELL_SIZE, startX + CELL_SIZE, startY + CELL_SIZE);
            if (maze[x][y].walls[2]) // Left
                SDL_RenderDrawLine(renderer, startX, startY, startX, startY + CELL_SIZE);
            if (maze[x][y].walls[3]) // Right
                SDL_RenderDrawLine(renderer, startX + CELL_SIZE, startY, startX + CELL_SIZE, startY + CELL_SIZE);
        }
    }

    // Highlight start and end points
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255); // Green for start
    SDL_Rect startRect = { startX * CELL_SIZE + 2, startY * CELL_SIZE + 2, CELL_SIZE - 4, CELL_SIZE - 4 };
    SDL_RenderFillRect(renderer, &startRect);

    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); // Red for end
    SDL_Rect endRect = { endX * CELL_SIZE + 2, endY * CELL_SIZE + 2, CELL_SIZE - 4, CELL_SIZE - 4 };
    SDL_RenderFillRect(renderer, &endRect);

    SDL_RenderPresent(renderer);
}

// Generate maze using DFS
void generateMaze()
{
    Stack stack;
    int totalCells = MAZE_WIDTH * MAZE_HEIGHT;
    int visitedCells = 1;

    int currentX = startX, currentY = startY;
    maze[currentX][currentY].visited = true;

    while (visitedCells < totalCells)
    {
        int neighbors[DIRECTION_COUNT][2];
        int neighborCount = 0;

        for (int i = 0; i < DIRECTION_COUNT; i++)
        {
            int nx = currentX + DX[i];
            int ny = currentY + DY[i];

            if (nx >= 0 && nx < MAZE_WIDTH && ny >= 0 && ny < MAZE_HEIGHT && !maze[nx][ny].visited)
            {
                neighbors[neighborCount][0] = nx;
                neighbors[neighborCount][1] = ny;
                neighborCount++;
            }
        }
        if (neighborCount > 0)
        {
            int chosen = rand() % neighborCount;
            int nextX = neighbors[chosen][0];
            int nextY = neighbors[chosen][1];

            if (nextX > currentX)
                maze[currentX][currentY].walls[3] = maze[nextX][nextY].walls[2] = false;
            if (nextX < currentX)
                maze[currentX][currentY].walls[2] = maze[nextX][nextY].walls[3] = false;
            if (nextY > currentY)
                maze[currentX][currentY].walls[1] = maze[nextX][nextY].walls[0] = false;
            if (nextY < currentY)
                maze[currentX][currentY].walls[0] = maze[nextX][nextY].walls[1] = false;

            stack.push(currentX, currentY);
            currentX = nextX;
            currentY = nextY;

            maze[currentX][currentY].visited = true;
            visitedCells++;
        }
        else
        {
            stack.peek(currentX, currentY);
            stack.pop();
        }

        drawMaze();
        SDL_Delay(10);
    }
}

// Solve maze using BFS
void solveMaze()
{
    bool visited[MAZE_WIDTH][MAZE_HEIGHT] = { false };
    int parentX[MAZE_WIDTH][MAZE_HEIGHT];
    int parentY[MAZE_WIDTH][MAZE_HEIGHT];

    Queue queue;
    queue.enqueue(startX, startY, -1, -1);

    visited[startX][startY] = true;

    while (!queue.isEmpty())
    {
        int x, y, px, py;
        queue.peek(x, y, px, py);
        queue.dequeue();

        parentX[x][y] = px;
        parentY[x][y] = py;

        if (x == endX && y == endY)
            break;

        for (int i = 0; i < DIRECTION_COUNT; i++)
        {
            int nx = x + DX[i];
            int ny = y + DY[i];

            if (nx >= 0 && nx < MAZE_WIDTH && ny >= 0 && ny < MAZE_HEIGHT && !visited[nx][ny])
            {
                if ((i == 0 && !maze[x][y].walls[0]) || (i == 1 && !maze[x][y].walls[1]) ||
                    (i == 2 && !maze[x][y].walls[2]) || (i == 3 && !maze[x][y].walls[3]))
                {
                    queue.enqueue(nx, ny, x, y);
                    visited[nx][ny] = true;
                }
            }
        }
    }

    int pathX = endX, pathY = endY;
    while (pathX != -1 && pathY != -1)
    {
        SDL_SetRenderDrawColor(renderer, 128, 0, 128, 255); // Purple
        SDL_Rect pathRect = { pathX * CELL_SIZE + 2, pathY * CELL_SIZE + 2, CELL_SIZE - 4, CELL_SIZE - 4 };
        SDL_RenderFillRect(renderer, &pathRect);

        int tempX = parentX[pathX][pathY];
        int tempY = parentY[pathX][pathY];
        pathX = tempX;
        pathY = tempY;

        SDL_RenderPresent(renderer);
        SDL_Delay(30);
    }
}

int main(int argc, char* args[])
{
    srand(static_cast<unsigned>(time(0)));

    if (!initSDL())
        return -1;

    generateMaze();
    solveMaze();

    SDL_Event e;
    bool quit = false;

    while (!quit)
    {
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
                quit = true;
        }
    }

    closeSDL();
    return 0;
}