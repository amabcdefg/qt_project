#include "board.h"
#include "player.h"
#include "agent.h"

#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QRegularExpression>
#include <QQueue>
#include <QMap>

Board::Board() {}

Board::~Board()
{
    // حذف همه cell های ساخته شده
    for (auto &row : m_rows)
        for (Cell *cell : row)
            delete cell;
}

// ══════════════════════════════════════════════
//  بارگذاری فایل grid (فرمت: |A01:1  |A02:0  |)
// ══════════════════════════════════════════════
bool Board::loadMapFromFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Board: cannot open map file:" << filePath;
        return false;
    }

    // پاک‌سازی قبلی
    for (auto &row : m_rows)
        for (Cell *cell : row) delete cell;
    m_rows.clear();
    m_offsetFlags.clear();
    m_cellMap.clear();

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString rawLine = in.readLine();
        if (rawLine.trimmed().isEmpty()) continue;

        bool isOffset = rawLine.startsWith("    ") || rawLine.startsWith("\t");
        BoardRow row  = parseMapLine(rawLine);

        if (!row.isEmpty()) {
            m_rows.append(row);
            m_offsetFlags.append(isOffset);

            // اضافه کردن به ایندکس سریع
            for (Cell *cell : row)
                m_cellMap[cell->tileId()] = cell;
        }
    }
    file.close();

    // ساخت گراف همسایگی
    buildNeighborGraph();

    qDebug() << "Map loaded:" << m_rows.size() << "rows,"
             << m_cellMap.size() << "cells";
    return true;
}

// ──────────────────────────────────────────────
//  parse یک خط grid
// ──────────────────────────────────────────────
BoardRow Board::parseMapLine(const QString &line)
{
    BoardRow row;
    QRegularExpression re(R"(\|([AB]\d+):([0-2])\s*)");
    auto it = re.globalMatch(line);
    while (it.hasNext()) {
        auto m = it.next();
        Cell *cell = new Cell(m.captured(1), m.captured(2).toInt());
        row.append(cell);
    }
    return row;
}

// ══════════════════════════════════════════════
//  ساخت گراف همسایگی
//
//  در grid شش‌ضلعی با offset:
//  سطر A (غیر offset):  همسایه‌ها در همان سطر (چپ/راست)
//                        + سطر B قبل و بعد (۲ تا)
//  سطر B (offset):       همسایه‌ها در همان سطر (چپ/راست)
//                        + سطر A قبل و بعد (۲ تا)
// ══════════════════════════════════════════════
void Board::buildNeighborGraph()
{
    int numRows = m_rows.size();

    for (int r = 0; r < numRows; ++r) {
        int numCols = m_rows[r].size();
        bool isOffset = m_offsetFlags[r];

        for (int c = 0; c < numCols; ++c) {
            Cell *cell = m_rows[r][c];

            // ─ همسایه چپ و راست (همان سطر) ─
            if (c > 0)           cell->addNeighbor(m_rows[r][c-1]);
            if (c < numCols - 1) cell->addNeighbor(m_rows[r][c+1]);

            // ─ همسایه‌های سطر قبل ─
            if (r > 0) {
                int prevRow = r - 1;
                int prevCols = m_rows[prevRow].size();
                if (!isOffset) {
                    // سطر A: سطر بالایی B است
                    // همسایه‌ها: col-1 و col از سطر B
                    if (c - 1 >= 0 && c - 1 < prevCols)
                        cell->addNeighbor(m_rows[prevRow][c-1]);
                    if (c < prevCols)
                        cell->addNeighbor(m_rows[prevRow][c]);
                } else {
                    // سطر B: سطر بالایی A است
                    // همسایه‌ها: col و col+1 از سطر A
                    if (c < prevCols)
                        cell->addNeighbor(m_rows[prevRow][c]);
                    if (c + 1 < prevCols)
                        cell->addNeighbor(m_rows[prevRow][c+1]);
                }
            }

            // ─ همسایه‌های سطر بعد ─
            if (r < numRows - 1) {
                int nextRow = r + 1;
                int nextCols = m_rows[nextRow].size();
                if (!isOffset) {
                    // سطر A: سطر پایینی B است
                    if (c - 1 >= 0 && c - 1 < nextCols)
                        cell->addNeighbor(m_rows[nextRow][c-1]);
                    if (c < nextCols)
                        cell->addNeighbor(m_rows[nextRow][c]);
                } else {
                    // سطر B: سطر پایینی A است
                    if (c < nextCols)
                        cell->addNeighbor(m_rows[nextRow][c]);
                    if (c + 1 < nextCols)
                        cell->addNeighbor(m_rows[nextRow][c+1]);
                }
            }
        }
    }
    qDebug() << "Neighbor graph built.";
}

// ══════════════════════════════════════════════
//  بارگذاری فایل state (مهره/mark/control)
//  فرمت: CellID:PlayerID,Type
//  مثال: A03:A,Scout  یا  A13:A,Mark  یا  A15:B,Control
// ══════════════════════════════════════════════
bool Board::loadStateFromFile(const QString &filePath,
                              Player *playerA, Player *playerB)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Board: cannot open state file:" << filePath;
        return false;
    }

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (!line.isEmpty())
            parseStateLine(line, playerA, playerB);
    }
    file.close();
    qDebug() << "State file loaded:" << filePath;
    return true;
}

// ──────────────────────────────────────────────
//  parse یک خط state
//  فرمت: CellID:PlayerID,Type
// ──────────────────────────────────────────────
void Board::parseStateLine(const QString &line,
                            Player *playerA, Player *playerB)
{
    // regex: TileID : PlayerChar , Type
    QRegularExpression re(R"(([AB]\d+):([AB]),(\w+))");
    auto match = re.match(line);
    if (!match.hasMatch()) return;

    QString cellId  = match.captured(1);               // مثلاً A03
    char    owner   = match.captured(2).at(0).toLatin1(); // 'A' یا 'B'
    QString type    = match.captured(3);               // Scout/Sniper/Seargeant/Mark/Control

    Cell *cell = cellById(cellId);
    if (!cell) {
        qWarning() << "State: cell not found:" << cellId;
        return;
    }

    Player *ownerPlayer = (owner == 'A') ? playerA : playerB;

    if (type == "Scout" || type == "Sniper" ||
        type == "Seargeant" || type == "Sergeant")
    {
        // مهره روی خانه قرار می‌گیرد
        AgentType agType;
        if      (type == "Scout")                      agType = AgentType::Scout;
        else if (type == "Sniper")                     agType = AgentType::Sniper;
        else                                           agType = AgentType::Sergeant;

        Agent *agent = ownerPlayer->getAgent(agType);
        if (agent) {
            agent->setCellId(cellId);
            cell->setAgent(agent, owner);
            qDebug() << "Placed" << type << "of player" << owner << "on" << cellId;
        }
    }
    else if (type == "Mark")
    {
        cell->setMark(owner, true);
        qDebug() << "Marked" << cellId << "for player" << owner;
    }
    else if (type == "Control")
    {
        ControlState cs = (owner == 'A') ? ControlState::PlayerA : ControlState::PlayerB;
        cell->setControlState(cs);
        ownerPlayer->addControlledCell();
        qDebug() << "Control" << cellId << "by player" << owner;
    }
}

// ══════════════════════════════════════════════
//  BFS — کوتاه‌ترین مسیر بین دو cell
//  برای محاسبه معیار حمله:
//    attackValue = جمع سپر زمین خانه‌های مسیر + HP مهره مقصد
//  خانه‌هایی که مهره خودی یا دشمن دارند از محاسبه سپر حذف می‌شوند
// ══════════════════════════════════════════════
BFSResult Board::bfs(const QString &srcId, const QString &dstId) const
{
    BFSResult result;
    Cell *src = cellById(srcId);
    Cell *dst = cellById(dstId);
    if (!src || !dst) return result;

    // visited و parent برای بازسازی مسیر
    QMap<Cell*, Cell*>  parent;     // cell → از کجا آمده
    QMap<Cell*, bool>   visited;
    QQueue<Cell*>       queue;

    visited[src] = true;
    parent[src]  = nullptr;
    queue.enqueue(src);

    while (!queue.isEmpty()) {
        Cell *current = queue.dequeue();

        if (current == dst) {
            // بازسازی مسیر از dst به src
            result.found = true;
            Cell *node = dst;
            while (node) {
                result.path.prepend(node);
                node = parent[node];
            }

            // محاسبه معیار حمله
            // = جمع سپر زمین خانه‌های بین src و dst
            //   (نه src، نه dst) + HP مهره dst
            int shieldSum = 0;
            for (int i = 1; i < result.path.size() - 1; ++i) {
                Cell *c = result.path[i];
                // خانه‌هایی که مهره دارند از محاسبه حذف می‌شوند (طبق PDF)
                if (!c->hasAgent())
                    shieldSum += c->difficulty();
            }

            // HP مهره مقصد
            int targetHP = dst->hasAgent() ? dst->agent()->maxHP() : 0;
            result.attackValue = shieldSum + targetHP;
            return result;
        }

        for (Cell *neighbor : current->neighbors()) {
            if (!visited.contains(neighbor)) {
                visited[neighbor]  = true;
                parent[neighbor]   = current;
                queue.enqueue(neighbor);
            }
        }
    }

    return result; // پیدا نشد
}

// ══════════════════════════════════════════════
//  دسترسی به cell
// ══════════════════════════════════════════════
int Board::colCount(int row) const
{
    if (row < 0 || row >= m_rows.size()) return 0;
    return m_rows[row].size();
}

Cell* Board::cellAt(int row, int col) const
{
    if (row < 0 || row >= m_rows.size())      return nullptr;
    if (col < 0 || col >= m_rows[row].size()) return nullptr;
    return m_rows[row][col];
}

Cell* Board::cellById(const QString &tileId) const
{
    return m_cellMap.value(tileId, nullptr);
}

bool Board::isOffsetRow(int row) const
{
    if (row < 0 || row >= m_offsetFlags.size()) return false;
    return m_offsetFlags[row];
}

QVector<Cell*> Board::getNeighbors(const QString &cellId) const
{
    Cell *cell = cellById(cellId);
    if (!cell) return {};
    return cell->neighbors();
}

// ──────────────────────────────────────────────
//  Debug
// ──────────────────────────────────────────────
void Board::printBoard() const
{
    for (int r = 0; r < m_rows.size(); ++r) {
        QString row = QString("Row%1[%2]: ").arg(r).arg(m_offsetFlags[r]?"B":"A");
        for (Cell *c : m_rows[r]) {
            row += QString("%1:%2").arg(c->tileId()).arg(c->difficulty());
            if (c->hasAgent())
                row += QString("(%1)").arg(c->agentOwner());
            row += " ";
        }
        qDebug() << row;
    }
}