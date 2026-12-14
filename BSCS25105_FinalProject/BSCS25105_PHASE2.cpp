#include <iostream>
#include <fstream>
#include <cstring>
#include "vector.h"
using namespace std;
// ---------------------------------------------------------------
// Playlist Manager: a demo application built only on the vector library.
// Every song is stored in a Vector of Song.
// ---------------------------------------------------------------
const int TITLE_LEN = 40;
const int ARTIST_LEN = 30;
const char* const FILE_NAME = "playlist.txt";
// Colors. Set USE_COLORS to false if the console shows strange symbols.
const bool USE_COLORS = true;
// Set CLEAR_SCREEN to false if the console shows strange symbols.
const bool CLEAR_SCREEN = true;
// Colour Codes
const char* const GREEN = "\033[38;2;29;185;84m";   
const char* const WHITE = "\033[1;97m";            
const char* const GRAY = "\033[90m";
const char* const RED = "\033[91m";
const char* const RESET = "\033[0m";
// Table column widths 
const int NO_W = 3;
const int TITLE_W = 24;
const int ARTIST_W = 16;
const int LENGTH_W = 6;
const int BAR_W = 10;
// struct songs
struct Song
{
    char title[TITLE_LEN];
    char artist[ARTIST_LEN];
    int seconds;
};
// Returns the color code, or nothing when colors are switched off.
static const char* color(const char* code)
{
    if (USE_COLORS)
    {
        return code;
    }
    return "";
}

// Compare functions for sort and find
static int compare_by_title(const void* a, const void* b)
{
    const Song* x = (const Song*)a;
    const Song* y = (const Song*)b;
    return strcmp(x->title, y->title);
}
static int compare_by_duration(const void* a, const void* b)
{
    int x = ((const Song*)a)->seconds;
    int y = ((const Song*)b)->seconds;
    if (x < y)
    {
        return -1;
    }
    if (x > y)
    {
        return 1;
    }
    return 0;
}
// Messages
static void say_ok(const char* text)
{
    cout << color(GREEN) << text << color(RESET) << endl;
}

static void say_error(const char* text)
{
    cout << color(RED) << text << color(RESET) << endl;
}

static void say_info(const char* text)
{
    cout << color(GRAY) << text << color(RESET) << endl;
}

static void report_error(const char* action, int code)
{
    cout << color(RED) << "Could not " << action << " (error code " << code << ")."
        << color(RESET) << endl;
}

// Input helpers
// Both return false when the input has ended

// Asks for a whole number from low to high and repeats until it is valid.
static bool read_int(const char* prompt, int low, int high, int* result)
{
    while (true)
    {
        cout << prompt << " (" << low << "-" << high << "): ";
        int value = 0;
        if (cin >> value)
        {
            cin.ignore(1000, '\n');
            if (value >= low && value <= high)
            {
                *result = value;
                return true;
            }
            cout << color(RED) << "Please enter a number from " << low << " to " << high
                << "." << color(RESET) << endl;
        }
        else
        {
            if (cin.eof())
            {
                return false;
            }
            cin.clear();
            cin.ignore(1000, '\n');
            say_error("That is not a number. Try again.");
        }
    }
}

// Asks for a line of text that is not empty and fits in the buffer.
static bool read_text(const char* prompt, char* buffer, int size)
{
    while (true)
    {
        cout << prompt;
        cin.getline(buffer, size);
        if (cin.eof() && buffer[0] == '\0')
        {
            return false;
        }
        if (cin.fail() && !cin.eof())
        {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << color(RED) << "That is too long (at most " << size - 1
                << " characters). Try again." << color(RESET) << endl;
            continue;
        }
        if (buffer[0] != '\0')
        {
            return true;
        }
        say_error("This cannot be empty. Try again.");
    }
}

// Asks for all the details of one song.
static bool read_song(Song* s)
{
    memset(s, 0, sizeof(Song));
    if (!read_text("Title: ", s->title, TITLE_LEN))
    {
        return false;
    }
    if (!read_text("Artist: ", s->artist, ARTIST_LEN))
    {
        return false;
    }
    int minutes = 0;
    int secs = 0;
    if (!read_int("Length minutes", 0, 99, &minutes))
    {
        return false;
    }
    if (!read_int("Length seconds", 0, 59, &secs))
    {
        return false;
    }
    s->seconds = minutes * 60 + secs;
    return true;
}

// Text helpers

// Writes a number as text. The buffer needs at least 5 characters.
static void make_number_text(int n, char* text)
{
    int pos = 0;
    if (n >= 1000)
    {
        text[pos++] = (char)('0' + (n / 1000) % 10);
    }
    if (n >= 100)
    {
        text[pos++] = (char)('0' + (n / 100) % 10);
    }
    if (n >= 10)
    {
        text[pos++] = (char)('0' + (n / 10) % 10);
    }
    text[pos++] = (char)('0' + n % 10);
    text[pos] = '\0';
}

// Writes a length (0 to 5999 seconds) as minutes:seconds, like 3:04.
static void make_time_text(int seconds, char* text)
{
    int minutes = seconds / 60;
    int secs = seconds % 60;
    int pos = 0;
    if (minutes >= 10)
    {
        text[pos++] = (char)('0' + minutes / 10);
    }
    text[pos++] = (char)('0' + minutes % 10);
    text[pos++] = ':';
    text[pos++] = (char)('0' + secs / 10);
    text[pos++] = (char)('0' + secs % 10);
    text[pos] = '\0';
}

// Drawing helpers
static void print_repeat(char ch, int count)
{
    for (int i = 0; i < count; i++)
    {
        cout << ch;
    }
}

// Prints the text in exactly width characters.
// A text that is too long is cut and ends with two dots.
static void print_cell(const char* text, int width)
{
    int length = (int)strlen(text);
    if (length <= width)
    {
        cout << text;
        print_repeat(' ', width - length);
    }
    else
    {
        for (int i = 0; i < width - 2; i++)
        {
            cout << text[i];
        }
        cout << "..";
    }
}

static void print_separator()
{
    cout << color(GREEN) << "|" << color(RESET);
}

// Prints one table cell: a separator, then the text in the given color.
static void print_text_cell(const char* text, int width, const char* code)
{
    print_separator();
    cout << ' ' << color(code);
    print_cell(text, width);
    cout << color(RESET) << ' ';
}

// Prints a horizontal line of the table
static void print_table_line()
{
    cout << color(GREEN) << "+";
    print_repeat('-', NO_W + 2);
    cout << "+";
    print_repeat('-', TITLE_W + 2);
    cout << "+";
    print_repeat('-', ARTIST_W + 2);
    cout << "+";
    print_repeat('-', LENGTH_W + 2);
    cout << "+";
    print_repeat('-', BAR_W + 2);
    cout << "+" << color(RESET) << endl;
}

static void print_song(const Song* s)
{
    char time_text[8];
    make_time_text(s->seconds, time_text);
    cout << color(WHITE) << s->title << color(RESET) << " by " << s->artist
        << " (" << time_text << ")" << endl;
}

// Shows how many songs there are and how much room the vector has.
static void print_usage_bar(const Vector* v)
{
    cout << color(GRAY) << "Vector: size " << vec_size(v) << ", capacity " << vec_capacity(v)
        << color(RESET);
    if (vec_capacity(v) <= 40)
    {
        cout << "  " << color(GREEN) << "[";
        for (size_t i = 0; i < vec_capacity(v); i++)
        {
            if (i < vec_size(v))
            {
                cout << '#';
            }
            else
            {
                cout << '.';
            }
        }
        cout << "]" << color(RESET);
    }
    cout << endl;
}

static void print_banner()
{
    cout << color(GREEN) << "+----------------------------------------+" << endl;
    cout << "|" << color(WHITE) << "            PLAYLIST MANAGER            " << color(GREEN)
        << "|" << endl;
    cout << "+----------------------------------------+" << color(RESET) << endl;
}

static void menu_item(int number, const char* text)
{
    cout << "  " << color(GREEN);
    if (number < 10)
    {
        cout << ' ';
    }
    cout << number << ". " << color(RESET) << text << endl;
}

static void show_menu(const Vector* v)
{
    cout << endl;
    print_banner();
    print_usage_bar(v);
    cout << endl;
    menu_item(1, "Add a song at the end");
    menu_item(2, "Insert a song at a position");
    menu_item(3, "Show the playlist");
    menu_item(4, "Delete a song");
    menu_item(5, "Edit a song");
    menu_item(6, "Sort the playlist");
    menu_item(7, "Search a song by title");
    menu_item(8, "Reverse the playlist");
    menu_item(9, "Save to file");
    menu_item(10, "Load from file");
    menu_item(11, "Clear the playlist");
    menu_item(0, "Exit");
}

// Menu actions
static void show_playlist(const Vector* v)
{
    cout << endl;
    if (vec_size(v) == 0)
    {
        say_info("The playlist is empty.");
        print_usage_bar(v);
        return;
    }
    int longest = 0;
    int total = 0;
    for (size_t i = 0; i < vec_size(v); i++)
    {
        Song s;
        vec_get(v, i, &s);
        if (s.seconds > longest)
        {
            longest = s.seconds;
        }
        total = total + s.seconds;
    }

    print_table_line();
    print_text_cell("No", NO_W, WHITE);
    print_text_cell("Title", TITLE_W, WHITE);
    print_text_cell("Artist", ARTIST_W, WHITE);
    print_text_cell("Length", LENGTH_W, WHITE);
    print_text_cell("", BAR_W, WHITE);
    print_separator();
    cout << endl;
    print_table_line();
    for (size_t i = 0; i < vec_size(v); i++)
    {
        Song s;
        vec_get(v, i, &s);
        char number_text[8];
        make_number_text((int)i + 1, number_text);
        char time_text[8];
        make_time_text(s.seconds, time_text);
        int filled = 0;
        if (longest > 0)
        {
            filled = s.seconds * BAR_W / longest;
            if (filled == 0 && s.seconds > 0)
            {
                filled = 1;
            }
        }
        char bar[BAR_W + 1];
        for (int j = 0; j < BAR_W; j++)
        {
            if (j < filled)
            {
                bar[j] = '#';
            }
            else
            {
                bar[j] = '.';
            }
        }
        bar[BAR_W] = '\0';
        print_text_cell(number_text, NO_W, GRAY);
        print_text_cell(s.title, TITLE_W, WHITE);
        print_text_cell(s.artist, ARTIST_W, GRAY);
        print_text_cell(time_text, LENGTH_W, GRAY);
        print_text_cell(bar, BAR_W, GREEN);
        print_separator();
        cout << endl;
    }
    print_table_line();
    cout << color(GRAY) << "Songs: " << vec_size(v) << "   Total length: " << total / 60
        << " min " << total % 60 << " sec" << color(RESET) << endl;
    print_usage_bar(v);
}

static void add_song(Vector* v)
{
    Song s;
    if (!read_song(&s))
    {
        return;
    }
    int rc = vec_push(v, &s);
    if (rc == VEC_OK)
    {
        say_ok("Song added.");
    }
    else
    {
        report_error("add the song", rc);
    }
}

static void insert_song(Vector* v)
{
    int position = 0;
    if (!read_int("Insert at position", 1, (int)vec_size(v) + 1, &position))
    {
        return;
    }
    Song s;
    if (!read_song(&s))
    {
        return;
    }
    int rc = vec_insert(v, (size_t)(position - 1), &s);
    if (rc == VEC_OK)
    {
        cout << color(GREEN) << "Song inserted at position " << position << "."
            << color(RESET) << endl;
    }
    else
    {
        report_error("insert the song", rc);
    }
}

static void delete_song(Vector* v)
{
    if (vec_size(v) == 0)
    {
        say_info("The playlist is empty.");
        return;
    }
    int position = 0;
    if (!read_int("Delete the song at position", 1, (int)vec_size(v), &position))
    {
        return;
    }
    Song s;
    vec_get(v, (size_t)(position - 1), &s);
    int rc = vec_erase(v, (size_t)(position - 1));
    if (rc == VEC_OK)
    {
        cout << color(GREEN) << "Deleted: " << s.title << color(RESET) << endl;
    }
    else
    {
        report_error("delete the song", rc);
    }
}

static void edit_song(Vector* v)
{
    if (vec_size(v) == 0)
    {
        say_info("The playlist is empty.");
        return;
    }
    int position = 0;
    if (!read_int("Edit the song at position", 1, (int)vec_size(v), &position))
    {
        return;
    }
    Song old_song;
    vec_get(v, (size_t)(position - 1), &old_song);
    cout << "Current song: ";
    print_song(&old_song);
    say_info("Enter the new details.");

    Song new_song;
    if (!read_song(&new_song))
    {
        return;
    }
    int rc = vec_set(v, (size_t)(position - 1), &new_song);
    if (rc == VEC_OK)
    {
        say_ok("Song updated.");
    }
    else
    {
        report_error("update the song", rc);
    }
}

static void sort_playlist(Vector* v)
{
    if (vec_size(v) < 2)
    {
        say_info("There is nothing to sort.");
        return;
    }
    cout << "1. By title (A to Z)" << endl;
    cout << "2. By length (shortest first)" << endl;
    int choice = 0;
    if (!read_int("Sort by", 1, 2, &choice))
    {
        return;
    }
    int rc = VEC_OK;
    if (choice == 1)
    {
        rc = vec_sort(v, compare_by_title);
    }
    else
    {
        rc = vec_sort(v, compare_by_duration);
    }
    if (rc == VEC_OK)
    {
        say_ok("The playlist is sorted.");
    }
    else
    {
        report_error("sort the playlist", rc);
    }
}

static void search_song(const Vector* v)
{
    if (vec_size(v) == 0)
    {
        say_info("The playlist is empty.");
        return;
    }
    Song key;
    memset(&key, 0, sizeof(Song));
    if (!read_text("Title to search: ", key.title, TITLE_LEN))
    {
        return;
    }
    long index = vec_find(v, &key, compare_by_title);
    if (index < 0)
    {
        say_error("No song with that title was found.");
        return;
    }
    Song found;
    vec_get(v, (size_t)index, &found);
    cout << color(GREEN) << "Found at position " << index + 1 << ": " << color(RESET);
    print_song(&found);
}

static void reverse_playlist(Vector* v)
{
    int rc = vec_reverse(v);
    if (rc == VEC_OK)
    {
        say_ok("The playlist is reversed.");
    }
    else
    {
        report_error("reverse the playlist", rc);
    }
}

static void clear_playlist(Vector* v)
{
    int answer = 0;
    if (!read_int("Remove all songs ? 1 = yes, 0 = no ", 0, 1, &answer))
    {
        return;
    }
    if (answer == 1)
    {
        vec_clear(v);
        say_ok("The playlist is cleared.");
    }
}

// title, artist and length in seconds.
static void save_playlist(const Vector* v)
{
    ofstream out(FILE_NAME);
    if (!out)
    {
        cout << color(RED) << "Could not open " << FILE_NAME << " for writing."
            << color(RESET) << endl;
        return;
    }
    out << vec_size(v) << "\n";
    for (size_t i = 0; i < vec_size(v); i++)
    {
        Song s;
        vec_get(v, i, &s);
        out << s.title << "\n" << s.artist << "\n" << s.seconds << "\n";
    }
    if (!out)
    {
        say_error("Something went wrong while writing the file.");
        return;
    }
    cout << color(GREEN) << "Saved " << vec_size(v) << " songs to " << FILE_NAME << "."
        << color(RESET) << endl;
}

// The songs are read into a new vector first, so the current playlist
// stays safe if the file is missing or damaged.
static void load_playlist(Vector* v)
{
    ifstream in(FILE_NAME);
    if (!in)
    {
        cout << color(RED) << "Could not open " << FILE_NAME << ". Save a playlist first."
            << color(RESET) << endl;
        return;
    }
    int count = 0;
    in >> count;
    in.ignore(1000, '\n');
    if (!in || count < 0)
    {
        say_error("The file is not a valid playlist.");
        return;
    }

    Vector loaded;
    if (vec_create(&loaded, sizeof(Song)) != VEC_OK)
    {
        say_error("Not enough memory to load the playlist.");
        return;
    }

    bool ok = true;
    for (int i = 0; i < count && ok; i++)
    {
        Song s;
        memset(&s, 0, sizeof(Song));
        in.getline(s.title, TITLE_LEN);
        in.getline(s.artist, ARTIST_LEN);
        in >> s.seconds;
        in.ignore(1000, '\n');
        if (!in || s.seconds < 0 || s.seconds > 5999 || vec_push(&loaded, &s) != VEC_OK)
        {
            ok = false;
        }
    }

    if (!ok)
    {
        vec_destroy(&loaded);
        say_error("The file is damaged. Nothing was loaded.");
        return;
    }

    vec_destroy(v);
    *v = loaded;
    cout << color(GREEN) << "Loaded " << count << " songs from " << FILE_NAME << "."
        << color(RESET) << endl;
}

// Clears the console, so only the new text is on the screen.
static void clear_screen()
{
    if (CLEAR_SCREEN)
    {
        cout << "\033[2J\033[H";
    }
}

static void pause_screen()
{
    cout << endl << color(GRAY) << "Press Enter to go back to the menu..." << color(RESET);
    cin.ignore(1000, '\n');
}

int main()
{
    Vector playlist;
    if (vec_create(&playlist, sizeof(Song)) != VEC_OK)
    {
        say_error("Could not create the playlist not enough memory.");
        return 1;
    }
    bool running = true;
    while (running)
    {
        clear_screen();
        show_menu(&playlist);
        int choice = 0;
        if (!read_int("Choose an option", 0, 11, &choice))
        {
            break;
        }
        clear_screen();
        switch (choice)
        {
        case 1:
            add_song(&playlist);
            break;
        case 2:
            insert_song(&playlist);
            break;
        case 3:
            show_playlist(&playlist);
            break;
        case 4:
            delete_song(&playlist);
            break;
        case 5:
            edit_song(&playlist);
            break;
        case 6:
            sort_playlist(&playlist);
            break;
        case 7:
            search_song(&playlist);
            break;
        case 8:
            reverse_playlist(&playlist);
            break;
        case 9:
            save_playlist(&playlist);
            break;
        case 10:
            load_playlist(&playlist);
            break;
        case 11:
            clear_playlist(&playlist);
            break;
        case 0:
            running = false;
            break;
        }

        if (choice != 0)
        {
            pause_screen();
        }
    }
    vec_destroy(&playlist);
    cout << "Goodbye!" << endl;
    return 0;
}