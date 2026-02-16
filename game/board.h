#ifndef BOARD_H
#define BOARD_H

#include <QString>
#include <QVector>
#include <QMap>
#include "cell.h"

class Player;

using BoardRow = QVector<Cell*>;

// ──────────────────────────────────────────────
//  نتیجه BFS: مسیر بین دو خانه
// ──────────────────────────────────────────────
struct BFSResult {
    bool           found = false;
    QVector<Cell*> path;          // مسیر از src تا dst (شامل هر دو)
    int            attackValue = 0; // جمع سپر زمین + HP مقصد
};

// ──────────────────────────────────────────────
//  کلاس Board
// ──────────────────────────────────────────────
class Board
{
public:
    Board();
    ~Board();

    // ── بارگذاری فایل‌ها ──
    bool loadMapFromFile(const QString &mapFilePath);    // فایل اول: grid
    bool loadStateFromFile(const QString &stateFilePath, // فایل دوم: مهره/mark/control
                           Player *playerA, Player *playerB);

    // ── دسترسی به cell ها ──
    int          rowCount()               const { return m_rows.size(); }
    int          colCount(int row)        const;
    Cell*        cellAt(int row, int col) const;
    Cell*        cellById(const QString &tileId) const; // دسترسی سریع با ID
    bool         isOffsetRow(int row)     const;

    // ── گراف همسایگی ──
    void buildNeighborGraph();   // بعد از loadMapFromFile باید فراخوانی شود

    // ── BFS ──
    //  پیدا کردن کوتاه‌ترین مسیر بین دو cell
    BFSResult bfs(const QString &srcId, const QString &dstId) const;

    //  همسایه‌های مستقیم یک cell
    QVector<Cell*> getNeighbors(const QString &cellId) const;

    void printBoard() const;

private:
    // parse فایل grid اصلی
    BoardRow parseMapLine(const QString &line);

    // parse فایل state (مهره/mark/control)
    void parseStateLine(const QString &line, Player *playerA, Player *playerB);

    // تبدیل TileID به (row, col)
    bool tileIdToIndex(const QString &tileId, int &row, int &col) const;

    QVector<BoardRow>  m_rows;
    QVector<bool>      m_offsetFlags;
    QMap<QString, Cell*> m_cellMap;  // ایندکس سریع: tileId → Cell*
};

#endif // BOARD_H