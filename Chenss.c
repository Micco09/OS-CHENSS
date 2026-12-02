#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

// added
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#define Pawn 1
#define Rook 2
#define Bishop 3
#define Knight 4
#define Queen 5
#define King 6
#define Empty 0

int board[8][8];
int color[8][8];
int boardColor[8][8] = {
    {1, 0, 1, 0, 1, 0, 1, 0},
    {0, 1, 0, 1, 0, 1, 0, 1},
    {1, 0, 1, 0, 1, 0, 1, 0},
    {0, 1, 0, 1, 0, 1, 0, 1},
    {1, 0, 1, 0, 1, 0, 1, 0},
    {0, 1, 0, 1, 0, 1, 0, 1},
    {1, 0, 1, 0, 1, 0, 1, 0},
    {0, 1, 0, 1, 0, 1, 0, 1}};

#define WHITE 1
#define BLACK 0
int turn = WHITE;
int white_player = 1;
int en_passant_row = -1;
int en_passant_col = -1;

// added
int server_sock[2], client_sock[2], port_no[2], client_size, n;
char buffer[256];
char msg[256];
struct sockaddr_in server_addr, client_addr[2];
// added
void die_with_error(char *error_msg)
{
    printf("%s", error_msg);
    exit(-1);
}
// added
void sendm(char mssg[])
{

    strcpy(buffer, mssg);
    n = send(client_sock[turn], buffer, strlen(buffer), 0);
    if (n < 0)
        die_with_error("Error: send() Failed.");
    bzero(buffer, 256);
}

void sendmall(char msg[])
{
    strcpy(buffer, msg);
    n = send(client_sock[0], buffer, strlen(buffer), 0);
    n = send(client_sock[1], buffer, strlen(buffer), 0);
    if (n < 0)
        die_with_error("Error: send() Failed.");
    bzero(buffer, 256);
}

/*
 * Returns a uniformly distributed result from 1 through 20. Rejected rand()
 * values avoid modulo bias; the random-number generator must be seeded by the
 * caller before this function is used.
 */
int roll_d20(void)
{
    int range = RAND_MAX - (RAND_MAX % 20);
    int roll;
    do
    {
        roll = rand();
    } while (roll >= range);
    return roll % 20 + 1;
}

int player_for_color(int pieceColor)
{
    if (pieceColor == WHITE)
        return white_player;
    return white_player == 1 ? 2 : 1;
}

/*
 * Clears the board and color arrays, then places both sides' pieces in their
 * standard chess starting positions. Empty squares remain marked as Empty.
 */
void init_board(void)
{
    memset(board, 0, sizeof(board));
    memset(color, 0, sizeof(color));
    en_passant_row = -1;
    en_passant_col = -1;

    int backrank[8] = {Rook, Knight, Bishop, Queen, King, Bishop, Knight, Rook};

    for (int i = 0; i < 8; i++)
    {
        board[0][i] = backrank[i];
        color[0][i] = BLACK;
        board[1][i] = Pawn;
        color[1][i] = BLACK;

        board[6][i] = Pawn;
        color[6][i] = WHITE;
        board[7][i] = backrank[i];
        color[7][i] = WHITE;
    }
}

void place_piece(int row, int col, int piece, int pieceColor)
{
    board[row][col] = piece;
    color[row][col] = pieceColor;
}

void setup_scenario(int scenario)
{
    turn = WHITE;
    en_passant_row = -1;
    en_passant_col = -1;

    if (scenario == 1)
    {
        init_board();
        return;
    }

    memset(board, 0, sizeof(board));
    memset(color, 0, sizeof(color));

    switch (scenario)
    {
    case 2:
        place_piece(7, 4, King, WHITE);
        place_piece(0, 4, King, BLACK);
        place_piece(3, 4, Pawn, WHITE);
        place_piece(3, 3, Pawn, BLACK);
        en_passant_row = 2;
        en_passant_col = 3;
        sendmall("En passant setup: White can try e5 to d6.\n");
        break;
    case 3:
        place_piece(7, 4, King, WHITE);
        place_piece(0, 4, King, BLACK);
        place_piece(4, 0, Rook, WHITE);
        place_piece(1, 0, Pawn, BLACK);
        sendmall("Capture setup: White's rook on a4 can capture the pawn on a7.\n");
        break;
    case 4:
        place_piece(7, 4, King, WHITE);
        place_piece(7, 7, Rook, WHITE);
        place_piece(0, 4, King, BLACK);
        sendmall("Castling setup: White can try e1 to g1.\n");
        break;
    case 5:
        place_piece(7, 4, King, WHITE);
        place_piece(0, 4, King, BLACK);
        place_piece(1, 0, Pawn, WHITE);
        sendmall("Promotion setup: White can move a7 to a8 to promote.\n");
        break;
    case 6:
        place_piece(7, 0, King, WHITE);
        place_piece(0, 4, King, BLACK);
        place_piece(1, 4, Rook, WHITE);
        turn = BLACK;
        sendmall("Check setup: Black is in check and should find a safe move.\n");
        break;
    case 7:
        place_piece(2, 5, King, WHITE);
        place_piece(0, 7, King, BLACK);
        place_piece(1, 6, Queen, WHITE);
        turn = BLACK;
        sendmall("Checkmate setup: Black is checkmated.\n");
        break;
    }
}

int choose_scenario(void)
{
    char selection[32];
    char *end;
    long scenario;

    sendm("Choose a game:\n");
    sendm("1. Standard game (return to standard game)\n");
    sendm("2. En passant\n");
    sendm("3. Taking pieces (one capture)\n");
    sendm("4. Castling\n");
    sendm("5. Promoting\n");
    sendm("6. Check\n");
    sendm("7. Checkmate\n");

    while (1)
    {
        sendm("Game (1-7): <");
        n = recv(client_sock[turn], selection, 32, 0);
        if (n < 0)
            die_with_error("Error: recv() Failed.");

        scenario = strtol(selection, &end, 10);
        while (*end != '\0' && isspace((unsigned char)*end))
            end++;
        if (end != selection && *end == '\0' && scenario >= 1 && scenario <= 7)
            return (int)scenario;
        sendm("Please enter a number from 1 to 7.\n");
    }
}

int choose_promotion_piece(void)
{
    char selection[32];

    while (1)
    {
        sendm("Choose promotion: Queen (Q), Rook (R), Bishop (B), or Knight (N): <");
        n = recv(client_sock[turn], selection, 32, 0);
        if (n < 0)
            die_with_error("Error: recv() Failed.");

        selection[strcspn(selection, "\r\n")] = '\0';
        char *choice = selection;
        while (*choice != '\0' && isspace((unsigned char)*choice))
            choice++;
        char *end = choice + strlen(choice);
        while (end > choice && isspace((unsigned char)end[-1]))
            end--;

        if (end - choice == 1)
        {
            switch (toupper((unsigned char)*choice))
            {
            case 'Q':
                return Queen;
            case 'R':
                return Rook;
            case 'B':
                return Bishop;
            case 'N':
                return Knight;
            }
        }

        sendmall("Please enter Q, R, B, or N.\n");
    }
}

/*
 Converts a piece identifier and its color into a UTF-8 board symbol. White
 uses the white chess glyphs and Black the black glyphs.
*/
const char *piece_char(int piece, int pieceColor)
{
    switch (piece)
    {
    case Pawn:
        return pieceColor == WHITE ? "P" : "p";
    case Rook:
        return pieceColor == WHITE ? "R" : "r";
    case Knight:
        return pieceColor == WHITE ? "N" : "n";
    case Bishop:
        return pieceColor == WHITE ? "B" : "b";
    case Queen:
        return pieceColor == WHITE ? "Q" : "q";
    case King:
        return pieceColor == WHITE ? "K" : "k";
    default:
        return "-";
    }
}

/*
 Prints the current global board to the console with chess file and rank
 labels. Occupied squares use piece_char(); empty squares use underscores.
*/
void displayboard(void)
{
    // sendmall("\n  a b c d e f g h`\n");
    sendmall("\n   a  b  c  d  e  f  g  h`\n");
    for (int r = 0; r < 8; r++)
    {
        snprintf(msg, sizeof(msg), "%d ", 8 - r);
        sendmall(msg);
        for (int c = 0; c < 8; c++)
        {
            // snprintf(msg, sizeof(msg), "%c ", board[r][c] ? piece_char(board[r][c], color[r][c])[0] : '_');
            snprintf(msg, sizeof(msg), "%c%c%c", boardColor[r][c] == 1 ? '.' : ',', board[r][c] ? piece_char(board[r][c], color[r][c])[0] : boardColor[r][c] == 1 ? '.'
                                                                                                                                                                  : ',',
                     boardColor[r][c] == 1 ? '.' : ',');
            sendmall(msg);
        }
        snprintf(msg, sizeof(msg), " %d\n", 8 - r);
        sendmall(msg);
    }
    // sendmall("` a b c d e f g h\n\n");
    sendmall("`  a  b  c  d  e  f  g  h\n\n");
}

/*
 Prompts for a chess square such as "e2" and converts it to a board index
 (row * 8 + column). Returns -1 for malformed input or input failure, and
 -2 when the user enters "q" or "quit", and -3 when they request the game
 selection menu.
*/
int input(char prompt[])
{
    sendm(prompt);
    char square[32];
    sleep(1);
    n = recv(client_sock[turn], square, 32, 0);
    if (n < 0)
        die_with_error("Error: recv() Failed.");
    if (square[0] == 'q' || square[0] == 'Q')
        return -2;
    if (square[0] == 's' || square[0] == 'S')
        return -3;
    if (n - 1 != 2)
        return -1;

    char file = (char)tolower((unsigned char)square[0]);
    char rank = square[1];

    if (file < 'a' || file > 'h' || rank < '1' || rank > '8')
        return -1;
    int row = 8 - (rank - '0');
    int col = file - 'a';
    return row * 8 + col;
}

/*
 Checks whether every square between two positions on the same rank or file
 is empty. The destination itself is not examined. Returns 1 for a clear
 straight path and 0 for a non-straight or obstructed path.
*/
int is_clear_straight_path(int fromRow, int fromCol, int toRow, int toCol)
{
    if (fromRow != toRow && fromCol != toCol)
        return 0;

    int stepRow = (toRow == fromRow) ? 0 : (toRow > fromRow ? 1 : -1);
    int stepCol = (toCol == fromCol) ? 0 : (toCol > fromCol ? 1 : -1);

    int r = fromRow + stepRow;
    int c = fromCol + stepCol;
    while (r != toRow || c != toCol)
    {
        if (board[r][c] != Empty)
            return 0;
        r += stepRow;
        c += stepCol;
    }
    return 1;
}

/*
 Checks whether every square between two positions on a diagonal is empty.
 The destination itself is not examined. Returns 1 for a clear diagonal path
 and 0 when the positions are not diagonal or an intermediate square blocks it.
*/
int is_clear_diagonal_path(int fromRow, int fromCol, int toRow, int toCol)
{
    if (abs(toRow - fromRow) != abs(toCol - fromCol))
        return 0;

    int stepRow = (toRow > fromRow) ? 1 : -1;
    int stepCol = (toCol > fromCol) ? 1 : -1;

    int r = fromRow + stepRow;
    int c = fromCol + stepCol;
    while (r != toRow || c != toCol)
    {
        if (board[r][c] != Empty)
            return 0;
        r += stepRow;
        c += stepCol;
    }
    return 1;
}

/*
 Tests a piece's movement pattern and any path or destination occupancy rules
 against the global board. Coordinates are zero-based board row and column.
 Returns 1 when the piece can make this geometric move and 0 otherwise; turn
 ownership and whether the move leaves its king in check are handled elsewhere.
*/
int is_legal_piece_move(int piece, int fromRow, int fromCol, int toRow, int toCol)
{
    if (fromRow == toRow && fromCol == toCol)
        return 0;

    int dRow = toRow - fromRow;
    int dCol = toCol - fromCol;
    int absRow = abs(dRow);
    int absCol = abs(dCol);
    int pieceColor = color[fromRow][fromCol];

    switch (piece)
    {
    case Pawn:
    {
        int forward = (pieceColor == WHITE) ? -1 : 1;
        int startRow = (pieceColor == WHITE) ? 6 : 1;

        /* 1 square straight push */
        if (dCol == 0 && dRow == forward)
        {
            return (board[toRow][toCol] == Empty);
        }
        /* 2 squares initial push */
        if (dCol == 0 && dRow == 2 * forward && fromRow == startRow)
        {
            return (board[fromRow + forward][fromCol] == Empty &&
                    board[toRow][toCol] == Empty);
        }
        /* Diagonal capture */
        if (absCol == 1 && dRow == forward)
        {
            if (board[toRow][toCol] == Empty &&
                toRow == en_passant_row && toCol == en_passant_col &&
                board[fromRow][toCol] == Pawn &&
                color[fromRow][toCol] != pieceColor)
                return 1;
            return (board[toRow][toCol] != Empty && color[toRow][toCol] != pieceColor);
        }
        return 0;
    }
    case Rook:
    {
        if (fromRow != toRow && fromCol != toCol)
            return 0;
        return is_clear_straight_path(fromRow, fromCol, toRow, toCol);
    }
    case Bishop:
    {
        if (absRow != absCol)
            return 0;
        return is_clear_diagonal_path(fromRow, fromCol, toRow, toCol);
    }
    case Knight:
    {
        return ((absRow == 1 && absCol == 2) || (absRow == 2 && absCol == 1));
    }
    case Queen:
    {
        if (fromRow == toRow || fromCol == toCol)
            return is_clear_straight_path(fromRow, fromCol, toRow, toCol);
        if (absRow == absCol)
            return is_clear_diagonal_path(fromRow, fromCol, toRow, toCol);
        return 0;
    }
    case King:
    {
        /* 1 square in any direction */
        if (absRow <= 1 && absCol <= 1)
            return 1;

        /* Castling (king moves 2 squares horizontally on back rank) */
        if (dRow == 0 && absCol == 2)
        {
            int homeRow = (pieceColor == WHITE) ? 7 : 0;
            if (fromRow != homeRow || fromCol != 4)
                return 0;

            /* Kingside */
            if (toCol == 6)
            {
                if (board[homeRow][7] == Rook && color[homeRow][7] == pieceColor &&
                    board[homeRow][5] == Empty && board[homeRow][6] == Empty)
                    return 1;
            }
            /* Queenside */
            else if (toCol == 2)
            {
                if (board[homeRow][0] == Rook && color[homeRow][0] == pieceColor &&
                    board[homeRow][1] == Empty && board[homeRow][2] == Empty && board[homeRow][3] == Empty)
                    return 1;
            }
        }
        return 0;
    }
    default:
        return 0;
    }
}

/*
 Searches the board for the king of kingColor. On success, writes its row and
 column through kRow and kCol and returns 1; returns 0 if that king is absent.
*/
int find_king(int kingColor, int *kRow, int *kCol)
{
    for (int r = 0; r < 8; r++)
    {
        for (int c = 0; c < 8; c++)
        {
            if (board[r][c] == King && color[r][c] == kingColor)
            {
                *kRow = r;
                *kCol = c;
                return 1;
            }
        }
    }
    return 0;
}

/*
 Determines whether the specified color's king is attacked by any opposing
 piece, using is_legal_piece_move() to test each enemy piece. Returns 1 when
 an attack is found and 0 otherwise; a missing king is treated as not in check.
*/
int is_in_check(int kingColor)
{
    int kRow = -1;
    int kCol = -1;
    if (!find_king(kingColor, &kRow, &kCol))
        return 0;

    int enemyColor = (kingColor == WHITE) ? BLACK : WHITE;
    for (int r = 0; r < 8; r++)
    {
        for (int c = 0; c < 8; c++)
        {
            if (board[r][c] != Empty && color[r][c] == enemyColor)
            {
                if (is_legal_piece_move(board[r][c], r, c, kRow, kCol))
                    return 1;
            }
        }
    }
    return 0;
}

/*
 Searches every piece belonging to playerColor and tries every possible
 destination. Each geometrically valid move is temporarily applied so the
 king can be checked, then the board is restored. Returns 1 as soon as a move
 that leaves the king safe is found, or 0 if no such move exists.
*/
int has_legal_moves(int playerColor)
{
    for (int fr = 0; fr < 8; fr++)
    {
        for (int fc = 0; fc < 8; fc++)
        {
            if (board[fr][fc] != Empty && color[fr][fc] == playerColor)
            {
                int p = board[fr][fc];
                for (int tr = 0; tr < 8; tr++)
                {
                    for (int tc = 0; tc < 8; tc++)
                    {
                        if (fr == tr && fc == tc)
                            continue;
                        if (board[tr][tc] != Empty && color[tr][tc] == playerColor)
                            continue;
                        if (!is_legal_piece_move(p, fr, fc, tr, tc))
                            continue;

                        int captureRow = tr;
                        int captureCol = tc;
                        if (p == Pawn && board[tr][tc] == Empty &&
                            fc != tc && tr == en_passant_row && tc == en_passant_col)
                        {
                            captureRow = fr;
                        }

                        /* Simulate move to check if it leaves own king in check */
                        int savedPiece = board[tr][tc];
                        int savedColor = color[tr][tc];
                        int savedCapturePiece = board[captureRow][captureCol];
                        int savedCaptureColor = color[captureRow][captureCol];

                        board[tr][tc] = p;
                        color[tr][tc] = playerColor;
                        board[fr][fc] = Empty;
                        if (captureRow != tr || captureCol != tc)
                        {
                            board[captureRow][captureCol] = Empty;
                            color[captureRow][captureCol] = Empty;
                        }

                        int inCheck = is_in_check(playerColor);

                        /* Revert move */
                        board[fr][fc] = p;
                        color[fr][fc] = playerColor;
                        board[tr][tc] = savedPiece;
                        color[tr][tc] = savedColor;
                        board[captureRow][captureCol] = savedCapturePiece;
                        color[captureRow][captureCol] = savedCaptureColor;

                        if (!inCheck)
                            return 1; /* Found at least one legal move */
                    }
                }
            }
        }
    }
    return 0;
}

/*
 Reads and validates the current player's move, including ownership, piece
 movement, and king safety. A legal non-capture moves normally; a capture
 rolls one d20 for each side and updates the board according to the result.
 Also completes castling and resolves pawn promotion when applicable, then switches
 turns. Returns 1 after a completed move, 0 for invalid/rejected input, -2
 when the user requests to forfeit, -3 to open the game selection menu, or -4 if promotion choice input ends unexpectedly.
*/
int move(void)
{
    sendm("===================================================\n");
    // int from = input("Move from (e.g. e2, 'scenario' to switch games, or 'q' to forfeit): <");
    int from = input("Move from (e.g. e2, or 'q' to forfeit): <");
    if (from == -3)
        return -3;
    if (from == -2)
        return -2;
    if (from < 0)
    {
        sendm("Invalid starting square.\n");
        return 0;
    }

    // int to = input("Move to (e.g. e4, 'scenario' to switch games, or 'q' to forfeit): <");
    int to = input("Move to (e.g. e4, or 'q' to forfeit): <");
    if (to == -3)
        return -3;
    if (to == -2)
        return -2;
    if (to < 0)
    {
        sendm("Invalid destination square.\n");
        return 0;
    }
    sendm("===================================================\n");
    if (from == to)
    {
        sendm("Starting square and destination cannot be the same.\n");
        return 0;
    }

    int fromRow = from / 8;
    int fromCol = from % 8;
    int toRow = to / 8;
    int toCol = to % 8;
    int piece = board[fromRow][fromCol];
    int movingColor = color[fromRow][fromCol];
    int enPassantCapture = piece == Pawn && board[toRow][toCol] == Empty &&
                           fromCol != toCol && toRow == en_passant_row &&
                           toCol == en_passant_col;
    int captureRow = enPassantCapture ? fromRow : toRow;
    int captureCol = toCol;

    if (piece == Empty)
    {
        sendm("There is no piece on that starting square.\n");
        return 0;
    }
    if (movingColor != turn)
    {
        sendm("That piece does not belong to the current player.\n");
        return 0;
    }
    if (color[toRow][toCol] == movingColor && board[toRow][toCol] != Empty)
    {
        sendm("The destination contains one of your own pieces.\n");
        return 0;
    }
    if (!is_legal_piece_move(piece, fromRow, fromCol, toRow, toCol))
    {
        sendm("That is not a legal move for that piece.\n");
        return 0;
    }

    /* Verify move does not leave own king in check */
    int savedDestPiece = board[toRow][toCol];
    int savedDestColor = color[toRow][toCol];
    int savedCapturePiece = board[captureRow][captureCol];
    int savedCaptureColor = color[captureRow][captureCol];

    board[toRow][toCol] = piece;
    color[toRow][toCol] = movingColor;
    board[fromRow][fromCol] = Empty;
    if (enPassantCapture)
    {
        board[captureRow][captureCol] = Empty;
        color[captureRow][captureCol] = Empty;
    }

    if (is_in_check(movingColor))
    {
        board[fromRow][fromCol] = piece;
        color[fromRow][fromCol] = movingColor;
        board[toRow][toCol] = savedDestPiece;
        color[toRow][toCol] = savedDestColor;
        board[captureRow][captureCol] = savedCapturePiece;
        color[captureRow][captureCol] = savedCaptureColor;
        sendm("Illegal move: this move puts or leaves your King in check!\n");
        return 0;
    }

    /* Restore the board after validating the move before resolving any capture. */
    board[fromRow][fromCol] = piece;
    color[fromRow][fromCol] = movingColor;
    board[toRow][toCol] = savedDestPiece;
    color[toRow][toCol] = savedDestColor;
    board[captureRow][captureCol] = savedCapturePiece;
    color[captureRow][captureCol] = savedCaptureColor;

    if (savedDestPiece != Empty || enPassantCapture)
    {
        int attackerRoll = roll_d20();
        int defenderRoll = roll_d20();
        sendmall("\n\n===================================================\n");
        snprintf(msg, sizeof(msg), "Capture roll: %s rolls %d; %s rolls %d.\n",
                 movingColor == WHITE ? "WHITE" : "BLACK", attackerRoll,
                 movingColor == WHITE ? "BLACK" : "WHITE", defenderRoll);
        sendmall(msg);

        if (attackerRoll > defenderRoll)
        {
            snprintf(msg, sizeof(msg), "%s wins the capture roll and takes the piece.\n",
                     movingColor == WHITE ? "WHITE" : "BLACK");
            sendmall(msg);
            sendmall("===================================================\n");
            board[toRow][toCol] = piece;
            color[toRow][toCol] = movingColor;
            board[fromRow][fromCol] = Empty;
            color[fromRow][fromCol] = Empty;
            if (enPassantCapture)
            {
                board[captureRow][captureCol] = Empty;
                color[captureRow][captureCol] = Empty;
            }
        }
        else if (attackerRoll < defenderRoll)
        {
            snprintf(msg, sizeof(msg), "%s wins the capture roll. The attacking piece is lost; "
                                       "the target stays in place.\n",
                     movingColor == WHITE ? "BLACK" : "WHITE");
            sendmall(msg);
            sendmall("===================================================\n");
            board[fromRow][fromCol] = Empty;
            color[fromRow][fromCol] = Empty;
            if (enPassantCapture)
            {
                board[toRow][toCol] = Empty;
                color[toRow][toCol] = Empty;
            }
        }
        else
        {
            sendmall("The rolls are tied. Both pieces are lost.\n");
            board[fromRow][fromCol] = Empty;
            color[fromRow][fromCol] = Empty;
            board[toRow][toCol] = Empty;
            color[toRow][toCol] = Empty;
            if (enPassantCapture)
            {
                board[captureRow][captureCol] = Empty;
                color[captureRow][captureCol] = Empty;
            }
        }
    }
    else
    {
        board[toRow][toCol] = piece;
        color[toRow][toCol] = movingColor;
        board[fromRow][fromCol] = Empty;
        color[fromRow][fromCol] = Empty;
    }

    en_passant_row = -1;
    en_passant_col = -1;
    if (piece == Pawn && abs(toRow - fromRow) == 2 &&
        board[toRow][toCol] == Pawn && color[toRow][toCol] == movingColor)
    {
        en_passant_row = (fromRow + toRow) / 2;
        en_passant_col = fromCol;
    }

    /* Castling: move the rook alongside king */
    if (piece == King && abs(toCol - fromCol) == 2)
    {
        if (toCol == 6)
        {
            board[fromRow][5] = Rook;
            color[fromRow][5] = movingColor;
            board[fromRow][7] = Empty;
        }
        else if (toCol == 2)
        {
            board[fromRow][3] = Rook;
            color[fromRow][3] = movingColor;
            board[fromRow][0] = Empty;
        }
    }

    /* Promotion requires winning an opposed roll; the player's roll sets the DC. */
    if (board[toRow][toCol] == Pawn && color[toRow][toCol] == movingColor &&
        ((movingColor == WHITE && toRow == 0) || (movingColor == BLACK && toRow == 7)))
    {
        int promotionRoll = roll_d20();
        int opponentRoll = roll_d20();
        snprintf(msg, sizeof(msg), "Promotion roll: %s rolls %d; %s rolls %d.\n",
                 movingColor == WHITE ? "WHITE" : "BLACK", promotionRoll,
                 movingColor == WHITE ? "BLACK" : "WHITE", opponentRoll);
        sendmall(msg);

        if (promotionRoll == 1)
        {
            sendmall("Natural 1: the pawn does not promote.\n");
        }
        else if (promotionRoll <= opponentRoll)
        {
            sendmall("The promotion roll was not higher; the pawn remains a pawn.\n");
        }
        else
        {
            int promotedPiece;
            if (promotionRoll == 20)
            {
                promotedPiece = choose_promotion_piece();
                if (promotedPiece == Empty)
                {
                    sendm("Promotion choice input ended unexpectedly.\n");
                    return -4;
                }
            }
            else if (promotionRoll <= 5)
            {
                promotedPiece = Knight;
            }
            else if (promotionRoll <= 10)
            {
                promotedPiece = Bishop;
            }
            else if (promotionRoll <= 15)
            {
                promotedPiece = Rook;
            }
            else
            {
                promotedPiece = Queen;
            }

            board[toRow][toCol] = promotedPiece;
            snprintf(msg, sizeof(msg), "Pawn promoted to %s.\n",
                     promotedPiece == Queen ? "Queen" : promotedPiece == Rook ? "Rook"
                                                    : promotedPiece == Bishop ? "Bishop"
                                                                              : "Knight");
            sendmall(msg);
        }
    }

    turn = (movingColor == WHITE) ? BLACK : WHITE;
    return 1;
}

/*
 Checks the current player's king and prints a warning if it is under attack.
 This function reports check without changing the board or the current turn.
*/
void check(void)
{
    if (is_in_check(turn))
    {
        snprintf(msg, sizeof(msg), "--> CHECK! %s King is under attack!\n", turn == WHITE ? "WHITE" : "BLACK");
        sendmall(msg);
    }
}

/*
 Evaluates the current player's position for checkmate or stalemate by
 combining is_in_check() with has_legal_moves(). Prints the appropriate
 result and returns 1 when either game-ending condition is reached; otherwise
 returns 0.
*/
int checkmate(void)
{
    if (is_in_check(turn) && !has_legal_moves(turn))
    {
        snprintf(msg, sizeof(msg), "CHECKMATE! %s wins the match!~\n", turn == WHITE ? "BLACK" : "WHITE");
        sendmall(msg);
        return 1;
    }
    else if (!is_in_check(turn) && !has_legal_moves(turn))
    {
        sendmall("\n-------------------------------------\n");
        sendmall("STALEMATE! The match ended in a draw.~\n");
        sendmall("==========================================\n");
        return 1;
    }
    return 0;
}

int show_game(int scenario)
{
    sendmall("-------------------------------------\n");
    sendmall("               CHENSS                \n");
    if (scenario == 1)
        sendmall("    Standard Chess Mechanics Mode    \n");
    else
    {
        snprintf(msg, sizeof(msg), "          Scenario %d Mode           \n", scenario);
        sendmall(msg);
    }
    sendmall("-------------------------------------\n");
    snprintf(msg, sizeof(msg), "Player 1: %s | Player 2: %s\n",
             white_player == 1 ? "WHITE" : "BLACK",
             white_player == 1 ? "BLACK" : "WHITE");
    sendmall("Enter moves like 'e2' then 'e4'.\n");
    sendmall("Type 'scenario' to switch games, or 'q' to forfeit.\n\n");

    displayboard();
    check();
    return checkmate();
}

/*
 Starts in the standard game and lets the user switch to scenarios at either
 move prompt. Terminal game outcomes end the program.
*/
int main(int argc, char *argv[])
{
    // added
    // init server
    if (argc < 2)
    {
        printf("Usage: %s port_no", argv[0]);
        exit(1);
    }

    printf("Server starting ...\n");
    // Create a socket for incoming connections
    server_sock[0] = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock[0] < 0)
        die_with_error("Error: socket() Failed.");

    server_sock[1] = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock[1] < 0)
        die_with_error("Error: socket() Failed.");

    // Bind socket to a port
    bzero((char *)&server_addr, sizeof(server_addr));
    port_no[0] = atoi(argv[1]);
    port_no[1] = atoi(argv[2]);
    server_addr.sin_family = AF_INET;         // Internet address
    server_addr.sin_addr.s_addr = INADDR_ANY; // Any incoming interface
    server_addr.sin_port = htons(port_no[0]); // Local port

    if (bind(server_sock[0], (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
        die_with_error("Error: bind() Failed.");

    server_addr.sin_port = htons(port_no[1]); // Local port

    if (bind(server_sock[1], (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
        die_with_error("Error: bind() Failed.");

    // Mark the socket so it will listen for incoming connections
    listen(server_sock[0], 5);
    printf("Server listening to port %d ...\n", port_no[0]);

    listen(server_sock[1], 5);
    printf("Server listening to port %d ...\n", port_no[1]);

    printf("Waiting for connection(s) ...\n");

    // Accept new connection
    client_size = sizeof(client_addr[0]);
    client_sock[0] = accept(server_sock[0], (struct sockaddr *)&client_addr[0], &client_size);
    if (client_sock[0] < 0)
        die_with_error("Error: accept() Failed.");

    printf("Client succesfully connected ...\n");

    client_size = sizeof(client_addr[1]);
    client_sock[1] = accept(server_sock[1], (struct sockaddr *)&client_addr[1], &client_size);
    if (client_sock[1] < 0)
        die_with_error("Error: accept() Failed.");

    printf("Client succesfully connected ...\n");

    // end init server

#ifdef _WIN32
    DWORD consoleMode;
    HANDLE outputHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetConsoleMode(outputHandle, &consoleMode) &&
        !SetConsoleOutputCP(CP_UTF8))
    {
        fprintf(stderr, "Warning: could not set the console output to UTF-8.\n");
    }
#endif

    srand((unsigned int)time(NULL));
    white_player = roll_d20() <= 10 ? 1 : 2;
    printf("%d", white_player);
    int client_socktemp1 = client_sock[0];
    int client_socktemp2 = client_sock[1];
    if (white_player - 1 == 1)
    {
        client_sock[0] = client_socktemp2;
        client_sock[1] = client_socktemp1;
    }
    int scenario = 1;
    setup_scenario(scenario);
    if (show_game(scenario))
        return 0;

    while (1)
    {
        sendmall("==================================================\n");
        snprintf(msg, sizeof(msg), " Player %d (%s)'s Turn\n",
                 player_for_color(turn), turn == WHITE ? "WHITE" : "BLACK");
        sendmall(msg);
        sendmall("==================================================\n\n");
        int res = move();
        if (res == -2)
        {
            int winnerColor = turn == WHITE ? BLACK : WHITE;
            snprintf(msg, sizeof(msg), "\nPlayer %d (%s) forfeited. Player %d (%s) wins!~\n",
                     player_for_color(turn), turn == WHITE ? "WHITE" : "BLACK",
                     player_for_color(winnerColor), winnerColor == WHITE ? "WHITE" : "BLACK");
            sendmall(msg);
            break;
        }
        if (res == -4)
            return 1;
        if (res == -3)
        {
            scenario = choose_scenario();
            if (scenario < 1)
            {
                sendm("Unable to read a game selection.\n");
                return 1;
            }
            setup_scenario(scenario);
            if (show_game(scenario))
                return 0;
            continue;
        }
        if (res == 1)
        {
            displayboard();

            int whiteKingRow = -1;
            int whiteKingCol = -1;
            int blackKingRow = -1;
            int blackKingCol = -1;
            int whiteKingAlive = find_king(WHITE, &whiteKingRow, &whiteKingCol);
            int blackKingAlive = find_king(BLACK, &blackKingRow, &blackKingCol);
            if (!whiteKingAlive || !blackKingAlive)
            {
                if (!whiteKingAlive && !blackKingAlive)
                    sendmall("Both Kings were lost. The game is a draw.~\n");
                else
                {
                    snprintf(msg, sizeof(msg), "%s King was lost. %s wins!~\n",
                             whiteKingAlive ? "BLACK" : "WHITE",
                             whiteKingAlive ? "WHITE" : "BLACK");
                    sendmall(msg);
                }
                return 0;
            }

            if (checkmate())
                return 0;
            check();
        }
    }

    printf("Closing connection ...\n");
    close(client_sock[0]);
    close(client_sock[1]);

    close(server_sock[0]);
    close(server_sock[1]);

    return 0;
}