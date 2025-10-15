#include <ncurses.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>

// You can adjust the frame rate to change the game speed. The demo runs at 4 frames per second.
#define FRAME_RATE 4
// constants for the grid size
#define GRID_WIDTH 37
#define GRID_HEIGHT 27


// contains attributes related to the player
struct player {
  int pos_x;
  int pos_y;
  int v_x;
  int v_y;
  bool is_win;
};

// different cell states in the grid
enum cell_type {
  PLAYER_1,
  PLAYER_2,
  BORDER,
  HIT,
  EMPTY,
};

/**
 * Sleep for a given number of milliseconds
 * \param   ms  The number of milliseconds to sleep for
 */
void sleep_ms(size_t ms) {
  struct timespec ts;
  size_t rem = ms % 1000;
  ts.tv_sec = (ms - rem) / 1000;
  ts.tv_nsec = rem * 1000000;

  // Sleep repeatedly as long as nanosleep is interrupted
  while (nanosleep(&ts, &ts) != 0) {}
}


// sets up the grid and places the player cells in their correct positions
void initialize_grid(enum cell_type *grid) {
  // sets the border and empty cells
  for (int row = 0; row < GRID_HEIGHT; row++) {
    for (int col = 0; col < GRID_WIDTH; col++) {
      switch (row) {
        case 0:
          grid[col] = BORDER;
          break;
        case GRID_HEIGHT - 1:
          grid[row * GRID_WIDTH + col] = BORDER;
          break;
        default:
          switch (col) {
            case 0:
              grid[row * GRID_WIDTH] = BORDER;
              break;
            case GRID_WIDTH - 1:
              grid[row * GRID_WIDTH + col] = BORDER;
              break;
            default:
              grid[row * GRID_WIDTH + col] = EMPTY;
          }
      }
    }
  }

  // sets the players initial positions
  grid[GRID_WIDTH + 18] = PLAYER_1;
  grid[25 * GRID_WIDTH + 18] = PLAYER_2;
}


// outputs the current grid state
void print_grid(const enum cell_type *grid) {
  init_pair(1, COLOR_BLACK, COLOR_WHITE);
  init_pair(2, COLOR_WHITE, COLOR_BLUE);
  init_pair(3, COLOR_WHITE, COLOR_YELLOW);
  init_pair(4, COLOR_WHITE, COLOR_RED);

  for (int row = 0; row < GRID_HEIGHT; row++) {
    for (int col = 0; col < GRID_WIDTH; col++) {
      // checks to see what type of cell the current one is and ncurses outputs it accordingly
      switch (grid[row * GRID_WIDTH + col]) {
        case PLAYER_1:
          attron(COLOR_PAIR(2));
          mvaddch(row, col * 2, ' ');
          addch(' ');
          attroff(COLOR_PAIR(2));
          break;
        case PLAYER_2:
          attron(COLOR_PAIR(3));
          mvaddch(row, col * 2, ' ');
          addch(' ');
          attroff(COLOR_PAIR(3));
          break;
        case BORDER:
          attron(COLOR_PAIR(1));
          mvaddch(row, col * 2, ' ');
          addch(' ');
          attroff(COLOR_PAIR(1));
          break;
        case HIT:
          attron(COLOR_PAIR(4));
          mvaddch(row, col * 2, ' ');
          addch(' ');
          attroff(COLOR_PAIR(4));
        default:
          break;
      }
    }
  }
}


// handles player movement. arrow keys for player 1 and WASD for player 2
void handle_movement(struct player *player1, struct player *player2, const int input) {
  // only allows the player's direction to change if they are currently not going in the opposite direction
  // (prevents the player from rotating 180 degrees and from moving diagonally)

  //player 1 movement handling
  if ((input == KEY_UP) && (player1->v_y != 1)) {
      player1->v_y = - 1;
    // stops the player from moving diagonally
      player1->v_x = 0;
  } else if ((input == KEY_DOWN) && (player1->v_y != -1)) {
    player1->v_y = 1;
    player1->v_x = 0;
  } else if ((input == KEY_LEFT) && (player1->v_x != 1)) {
    player1->v_x = -1;
    player1->v_y = 0;
  } else if ((input == KEY_RIGHT) && (player1->v_x != -1)) {
    player1->v_x = 1;
    player1->v_y = 0;

    // player 2 movement handling
  } else if ((input == 'w') && (player2->v_y != 1)) {
    player2->v_y = -1;
    player2->v_x = 0;
  } else if ((input == 's') && (player2->v_y != -1)) {
    player2->v_y = 1;
    player2->v_x = 0;
  } else if ((input == 'a') && (player2->v_x != 1)) {
    player2->v_x = -1;
    player2->v_y = 0;
  } else if ((input == 'd') && (player2->v_x != -1)) {
    player2->v_x = 1;
    player2->v_y = 0;
  }
}

// updates the player's positions in the grid
void update_players(struct player *player_1, struct player *player_2, enum cell_type *grid) {
  // updates player 1's position
  player_1->pos_x += player_1->v_x;
  player_1->pos_y += player_1->v_y;

  // updates the grid with a new cell for player 1
  grid[player_1->pos_y * GRID_WIDTH + player_1->pos_x] = PLAYER_1;

  // updates player 2's position
  player_2->pos_x += player_2->v_x;
  player_2->pos_y += player_2->v_y;

  // updates the grid with a new cell for player 2
  grid[player_2->pos_y * GRID_WIDTH + player_2->pos_x] = PLAYER_2;
}

// checks for each player's collisions with either the border wall, themselves or the other player
void check_player_collisions(struct player *player1, struct player *player2, enum cell_type *grid) {
  // check for collisions for player 1
    // horizontal collisions
    // checks for collisions when moving to the right
  if ((player1->v_x == 1) && (grid[player1->pos_y * GRID_WIDTH + player1->pos_x + 1] != EMPTY)) {
    grid[player1->pos_y * GRID_WIDTH + player1->pos_x + 1] = HIT;
    player2->is_win = true;
    // checks for collisions when moving to the left
  } else if ((player1->v_x == - 1) && (grid[player1->pos_y * GRID_WIDTH + player1->pos_x - 1] != EMPTY)) {
    grid[player1->pos_y * GRID_WIDTH + player1->pos_x - 1] = HIT;
    player2->is_win = true;
    // vertical collisions
    // checks for collisions when moving down
  } else if ((player1->v_y == 1) && (grid[(player1->pos_y + 1) * GRID_WIDTH + player1->pos_x] != EMPTY)) {
    grid[(player1->pos_y + 1) * GRID_WIDTH + player1->pos_x] = HIT;
    player2->is_win = true;
    // checks for collisions when moving up
  } else if ((player1->v_y == - 1) && (grid[(player1->pos_y - 1) * GRID_WIDTH + player1->pos_x] != EMPTY)) {
    grid[(player1->pos_y - 1) * GRID_WIDTH + player1->pos_x] = HIT;
    player2->is_win = true;
  }

  // check collisions for player 2
    // horizontal collisions
    // checks for collisions when moving to the right
  if ((player2->v_x == 1) && (grid[player2->pos_y * GRID_WIDTH + player2->pos_x + 1] != EMPTY)) {
    grid[player2->pos_y * GRID_WIDTH + player2->pos_x + 1] = HIT;
    player1->is_win = true;
    // checks for collisions when moving to the left
  } else if ((player2->v_x == - 1) && (grid[player2->pos_y * GRID_WIDTH + player2->pos_x - 1] != EMPTY)) {
    grid[player2->pos_y * GRID_WIDTH + player2->pos_x - 1] = HIT;
    player1->is_win = true;
    // vertical collisions
    // checks for collisions when moving down
  } else if ((player2->v_y == 1) && (grid[(player2->pos_y + 1) * GRID_WIDTH + player2->pos_x] != EMPTY)) {
    grid[(player2->pos_y + 1) * GRID_WIDTH + player2->pos_x] = HIT;
    player1->is_win = true;
    // checks for collisions when moving up
  } else if ((player2->v_y == - 1) && (grid[(player2->pos_y - 1) * GRID_WIDTH + player2->pos_x] != EMPTY)) {
    grid[(player2->pos_y - 1) * GRID_WIDTH + player2->pos_x] = HIT;
    player1->is_win = true;
  }
}

// outputs whether a specific player wins or ties
void print_win(const struct player *player1, const struct player *player2, enum cell_type *grid) {
  init_pair(1, COLOR_BLACK, COLOR_WHITE);
  attron(COLOR_PAIR(1));

  // for the box that shows up behind the text
  for (int row = 10; row <= 16; row++) {
    for (int col = 25; col < 49; col++) {
      mvaddch(row, col, ' ');
      addch(' ');
    }
  }

  // the messages
  if (player1->is_win && player2->is_win) {
    mvprintw(12, 31, "it's a tie!");
  } else if (player1->is_win) {
    mvprintw(12, 31, "player 1 wins!");
  } else if (player2->is_win) {
    mvprintw(12, 31, "player 2 wins!");
  }
  mvprintw(14, 27, "press [space] to exit");

  attroff(COLOR_PAIR(1));
}

int main() {
  // Set up ncurses
  initscr();              // Initialize the standard window
  noecho();               // Don't display keys when they are typed
  nodelay(stdscr, true);  // Set up non-blocking input with getch()
  keypad(stdscr, true);   // Allow arrow keys
  curs_set(false);        // Hide the cursor
  start_color();          //

  // initializing the players and grid
  enum cell_type grid[GRID_WIDTH * GRID_HEIGHT];
  initialize_grid(grid);
  struct player player_1 = {18, 1, 0, 1, false};
  struct player player_2 = {18, GRID_HEIGHT - 2, 0, -1, false};

  // game loop
  bool running = true;
  bool game_over = false;
  while (running) {
    // collecting user input
    int input;
    while ((input = getch()) != ERR) {
      if (!game_over) {
        if (input == 'q') {
          running = false;
        } else {
          handle_movement(&player_1, &player_2, input);
        }
      } else if (input == ' ') {
        running = false;
      }
    }

    // updates player positions and checks for collisions
    update_players(&player_1, &player_2, grid);
    check_player_collisions(&player_1, &player_2, grid);


    // stops player movement if a player (or more) wins
    if (player_1.is_win || player_2.is_win) {
      player_1.v_x = 0;
      player_1.v_y = 0;
      player_2.v_x = 0;
      player_2.v_y = 0;
      game_over = true;
    }

    clear();
    print_grid(grid);
    // outputs the winner if the game is over
    if (game_over) {
      print_win(&player_1, &player_2, grid);
    }
    refresh();
    sleep_ms(1000 / FRAME_RATE);
  }

  // Shut down
  endwin();
}
