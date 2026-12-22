//-----------------------------------------------------------------------------
//勇者AI
//マップ全体の巡回・経路探索・攻撃判断
//ワープ通路・沼地対応
//-----------------------------------------------------------------------------
#include "MyPG.h"
#include "Task_AI.h"
#include "Task_Board.h"
#include "Task_Player.h"
#include "Task_Game.h"
#include "Task_Item.h"
#include <cmath>

namespace AI
{
    //-------------------------------------------------------------------------
    //初期化
    //-------------------------------------------------------------------------
    bool Object::Initialize()
    {
        BTask::Initialize("本編", "勇者AI", true);

        //勇者を取得
        this->enemy = ge->GetTask<Enemy::Object>(
            Enemy::defGroupName,
            Enemy::defName
        );

        //魔王の初期位置
        this->playerX = 0;
        this->playerY = 0;

        //追跡状態
        this->chasing = false;

        //AIカウンター
        this->aiCnt = 0;

        //アイテム自動使用タイマー
        this->autoUseTimer = 0;

        //探索位置
        this->startX = 0;
        this->startY = 0;

        //目標位置
        this->goalX = 0;
        this->goalY = 0;

        //次の移動先
        this->nextX = 0;
        this->nextY = 0;

        //巡回先
        this->patrolX = 0;
        this->patrolY = 0;
        this->patrolTarget = false;

        //訪問回数・探索情報を初期化
        for (int y = 0; y < 15; y++)
        {
            for (int x = 0; x < 38; x++)
            {
                this->visitCount[y][x] = 0;
                this->distance[y][x] = -1;
                this->searched[y][x] = false;

                this->firstX[y][x] = -1;
                this->firstY[y][x] = -1;
            }
        }

        return true;
    }

    //-------------------------------------------------------------------------
    //終了処理
    //-------------------------------------------------------------------------
    bool Object::Finalize()
    {
        this->enemy.reset();

        return true;
    }

    //-------------------------------------------------------------------------
    //魔王の位置を設定
    //-------------------------------------------------------------------------
    void Object::SetPlayerPosition(int x, int y)
    {
        this->playerX = x;
        this->playerY = y;
    }

    //-------------------------------------------------------------------------
    //通行可能か判定
    //-------------------------------------------------------------------------
    bool Object::CheckMove(int x, int y)
    {
        //マップ外
        if (x < 0 || x >= 38)
        {
            return false;
        }

        if (y < 0 || y >= 15)
        {
            return false;
        }

        //マップ取得
        Board::Object::SP board =
            ge->GetTask<Board::Object>(
                Board::defGroupName,
                Board::defName
            );

        if (board == nullptr)
        {
            return false;
        }

        //壁なら通れない
        if (board->IsWall(x, y))
        {
            return false;
        }

        return true;
    }

    //-------------------------------------------------------------------------
    //ワープを考慮した移動先を取得
    //-------------------------------------------------------------------------
    bool Object::GetNextPoint(
        int x, int y,
        int& nx, int& ny
    )
    {
        //移動先が通行可能か確認
        if (!this->CheckMove(x, y))
        {
            return false;
        }

        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName,
            Board::defName
        );

        if (board == nullptr)
        {
            return false;
        }

        //通常の移動先
        nx = x;
        ny = y;

        //ワープ先
        int wx;
        int wy;

        //ワープ入口の場合
        if (board->GetWarpPoint(x, y, wx, wy))
        {
            //ワープ先が通行可能か確認
            if (!this->CheckMove(wx, wy))
            {
                return false;
            }

            //ワープ後の位置を移動先にする
            nx = wx;
            ny = wy;
        }

        return true;
    }

    //-------------------------------------------------------------------------
    //移動にかかるコストを取得
    //-------------------------------------------------------------------------
    int Object::GetMoveCost(
        int x, int y,
        int nx, int ny
    )
    {
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName,
            Board::defName
        );

        if (board == nullptr)
        {
            return 1;
        }

        //現在位置が沼地の場合
        if (board->IsMud(x, y))
        {
            return 2;
        }

        //移動先が沼地の場合
        if (board->IsMud(nx, ny))
        {
            return 2;
        }

        //通常の通路
        return 1;
    }

    //-------------------------------------------------------------------------
    //ダイクストラ法で全マスへの経路を探索
    //-------------------------------------------------------------------------
    bool Object::SearchAllRoute()
    {
        if (this->enemy == nullptr)
        {
            return false;
        }

        //探索情報を初期化
        for (int y = 0; y < 15; y++)
        {
            for (int x = 0; x < 38; x++)
            {
                this->distance[y][x] = -1;
                this->searched[y][x] = false;

                this->firstX[y][x] = -1;
                this->firstY[y][x] = -1;
            }
        }

        //勇者の現在位置
        this->startX = this->enemy->mapX;
        this->startY = this->enemy->mapY;

        //開始位置を確認
        if (!this->CheckMove(
            this->startX,
            this->startY))
        {
            return false;
        }

        //開始位置の距離は0
        this->distance[this->startY][this->startX] = 0;

        //上下左右
        int dx[4] = { 0, -1, 1, 0 };
        int dy[4] = { 1, 0, 0, -1 };

        //最大570マスを探索
        for (int count = 0; count < 570; count++)
        {
            int x = -1;
            int y = -1;

            int minDistance = 1000000;

            //-------------------------------------------------------------
            //まだ探索していない最も近いマスを探す
            //-------------------------------------------------------------
            for (int sy = 0; sy < 15; sy++)
            {
                for (int sx = 0; sx < 38; sx++)
                {
                    //探索済み
                    if (this->searched[sy][sx])
                    {
                        continue;
                    }

                    //まだ経路が見つかっていない
                    if (this->distance[sy][sx] == -1)
                    {
                        continue;
                    }

                    //移動コストが最も小さいマス
                    if (this->distance[sy][sx] < minDistance)
                    {
                        minDistance =
                            this->distance[sy][sx];

                        x = sx;
                        y = sy;
                    }
                }
            }

            //探索できるマスがなくなった
            if (x == -1 || y == -1)
            {
                break;
            }

            //探索済みにする
            this->searched[y][x] = true;

            //-------------------------------------------------------------
            //上下左右の4方向を探索
            //-------------------------------------------------------------
            for (int i = 0; i < 4; i++)
            {
                //実際に移動する隣のマス
                int moveX = x + dx[i];
                int moveY = y + dy[i];

                //移動後の位置
                int nx;
                int ny;

                //ワープを考慮した移動先を取得
                if (!this->GetNextPoint(
                    moveX, moveY,
                    nx, ny))
                {
                    continue;
                }

                //探索済みの場合
                if (this->searched[ny][nx])
                {
                    continue;
                }

                //通常通路なら1、沼地なら2
                int cost = this->GetMoveCost(
                    x, y,
                    moveX, moveY
                );

                //移動後の合計コスト
                int newDistance =
                    this->distance[y][x] + cost;

                //まだ経路が見つかっていない場合
                //または今までより短い経路の場合
                if (this->distance[ny][nx] == -1 ||
                    newDistance < this->distance[ny][nx])
                {
                    //距離を更新
                    this->distance[ny][nx] = newDistance;

                    //-----------------------------------------------------
                    //最初に移動するマスを保存
                    //-----------------------------------------------------
                    if (x == this->startX &&
                        y == this->startY)
                    {
                        //勇者の隣にある実際の移動先
                        this->firstX[ny][nx] = moveX;
                        this->firstY[ny][nx] = moveY;
                    }
                    else
                    {
                        //それまでの経路の最初の移動先
                        this->firstX[ny][nx] =
                            this->firstX[y][x];

                        this->firstY[ny][nx] =
                            this->firstY[y][x];
                    }
                }
            }
        }

        return true;
    }

    //-------------------------------------------------------------------------
    //目標までの最短経路を探索
    //-------------------------------------------------------------------------
    bool Object::SearchRoute()
    {
        if (this->enemy == nullptr)
        {
            return false;
        }

        //目標位置を確認
        if (!this->CheckMove(
            this->goalX,
            this->goalY))
        {
            return false;
        }

        //現在位置と目標位置が同じ場合
        if (this->enemy->mapX == this->goalX &&
            this->enemy->mapY == this->goalY)
        {
            return false;
        }

        //全マスへの経路を探索
        if (!this->SearchAllRoute())
        {
            return false;
        }

        //目標への経路が見つからない場合
        if (this->distance[this->goalY][this->goalX] == -1)
        {
            return false;
        }

        //次に移動するマス
        this->nextX =
            this->firstX[this->goalY][this->goalX];

        this->nextY =
            this->firstY[this->goalY][this->goalX];

        //移動先を確認
        if (!this->CheckMove(
            this->nextX,
            this->nextY))
        {
            return false;
        }

        return true;
    }

    //-------------------------------------------------------------------------
    //巡回先を決定
    //訪問回数が少ないマスを優先する
    //-------------------------------------------------------------------------
    void Object::SetPatrolTarget()
    {
        if (this->enemy == nullptr)
        {
            return;
        }

        this->patrolTarget = false;

        //現在位置
        int nowX = this->enemy->mapX;
        int nowY = this->enemy->mapY;

        //現在位置から各マスへの経路を探索
        if (!this->SearchAllRoute())
        {
            return;
        }

        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName,
            Board::defName
        );

        if (board == nullptr)
        {
            return;
        }

        //-------------------------------------------------------------
        //訪問回数が少なく、遠くにあるマスを選ぶ
        //-------------------------------------------------------------
        int bestCount = 1000000;
        int bestDistance = -1;

        int bestX = nowX;
        int bestY = nowY;

        bool found = false;

        for (int y = 0; y < 15; y++)
        {
            for (int x = 0; x < 38; x++)
            {
                //到達できないマスは除外
                if (this->distance[y][x] == -1)
                {
                    continue;
                }

                //現在位置は除外
                if (x == nowX && y == nowY)
                {
                    continue;
                }

                //ワープ入口は巡回先にしない
                if (board->IsWarp(x, y))
                {
                    continue;
                }

                int count = this->visitCount[y][x];
                int dist = this->distance[y][x];

                //訪問回数が少ないマスを優先
                if (count < bestCount)
                {
                    bestCount = count;
                    bestDistance = dist;

                    bestX = x;
                    bestY = y;

                    found = true;
                }

                //訪問回数が同じなら遠いマス
                else if (count == bestCount &&
                    dist > bestDistance)
                {
                    bestDistance = dist;

                    bestX = x;
                    bestY = y;

                    found = true;
                }
            }
        }

        //巡回先を設定
        if (found)
        {
            this->patrolX = bestX;
            this->patrolY = bestY;

            this->patrolTarget = true;
        }
        else
        {
            this->patrolTarget = false;
        }
    }

    //-------------------------------------------------------------------------
    //勇者の移動方向を設定
    //-------------------------------------------------------------------------
    void Object::SetNextMove(int x, int y)
    {
        if (this->enemy == nullptr)
        {
            return;
        }

        //移動中は変更しない
        if (this->enemy->moving)
        {
            return;
        }

        //移動できない状態
        if (!this->enemy->CanMove())
        {
            return;
        }

        //移動先が通行可能か確認
        if (!this->CheckMove(x, y))
        {
            return;
        }

        //現在位置
        int nowX = this->enemy->mapX;
        int nowY = this->enemy->mapY;

        //移動方向
        int dx = x - nowX;
        int dy = y - nowY;

        //上下左右の1マスだけ
        if (dx == 1 || dx == -1)
        {
            if (dy != 0)
            {
                return;
            }
        }
        else if (dy == 1 || dy == -1)
        {
            if (dx != 0)
            {
                return;
            }
        }
        else
        {
            return;
        }

        //BCharaの移動処理
        //ワープ処理もBChara側で行う
        this->enemy->SetMoveDirection(dx, dy);
    }

    //-------------------------------------------------------------------------
    //巡回処理
    //-------------------------------------------------------------------------
    void Object::Patrol()
    {
        if (this->enemy == nullptr)
        {
            return;
        }

        if (this->enemy->moving)
        {
            return;
        }

        //現在位置
        int x = this->enemy->mapX;
        int y = this->enemy->mapY;

        //現在位置が正しいか確認
        if (!this->CheckMove(x, y))
        {
            return;
        }

        //現在のマスの訪問回数を増やす
        this->visitCount[y][x]++;

        //巡回先に到着した場合
        if (this->patrolTarget)
        {
            if (x == this->patrolX &&
                y == this->patrolY)
            {
                this->patrolTarget = false;
            }
        }

        //巡回先がない場合は決める
        if (!this->patrolTarget)
        {
            this->SetPatrolTarget();
        }

        if (!this->patrolTarget)
        {
            return;
        }

        //巡回先を探索の目標にする
        this->goalX = this->patrolX;
        this->goalY = this->patrolY;

        //最短経路で巡回先へ進む
        if (this->SearchRoute())
        {
            this->SetNextMove(
                this->nextX,
                this->nextY
            );
        }
        else
        {
            //経路が見つからなければ別の場所を選ぶ
            this->patrolTarget = false;
        }
    }

    //-------------------------------------------------------------------------
    //魔王を追跡
    //-------------------------------------------------------------------------
    void Object::Chase()
    {
        if (this->enemy == nullptr)
        {
            return;
        }

        if (this->enemy->moving)
        {
            return;
        }

        //-------------------------------------------------------------
        //魔王の位置が通行可能か確認
        //-------------------------------------------------------------
        //ドラゴンが壁や家の上にいる場合
        if (!this->CheckMove(
            this->playerX,
            this->playerY))
        {
            //追跡を中断
            this->chasing = false;

            //通常の巡回に戻る
            this->Patrol();

            return;
        }

        //魔王の位置を目標にする
        this->goalX = this->playerX;
        this->goalY = this->playerY;

        //最短経路を探索
        if (this->SearchRoute())
        {
            this->SetNextMove(
                this->nextX,
                this->nextY
            );
        }
        else
        {
            //同じマスにいる場合は移動しない
            if (this->enemy->mapX == this->playerX &&
                this->enemy->mapY == this->playerY)
            {
                return;
            }

            //追跡できない場合は巡回する
            this->chasing = false;

            this->Patrol();
        }
    }

    //-------------------------------------------------------------------------
    //攻撃判断
    //-------------------------------------------------------------------------
    void Object::CheckAttack()
    {
        if (this->enemy == nullptr)
        {
            return;
        }

        if (!this->enemy->IsAttackReady())
        {
            return;
        }

        //-------------------------------------------------------------
        //魔王タスクを取得
        //-------------------------------------------------------------
        Player::Object::SP player =
            ge->GetTask<Player::Object>(
                Player::defGroupName,
                Player::defName
            );

        if (player == nullptr)
        {
            return;
        }

        //-------------------------------------------------------------
        //ドラゴンの飛行中は攻撃しない
        //-------------------------------------------------------------
        if (player->IsFlying())
        {
            return;
        }

        //魔王の無敵時間中は攻撃しない
        if (player->IsInvincible())
        {
            return;
        }

        //-------------------------------------------------------------
        //魔王との実際の位置関係
        //-------------------------------------------------------------
        float dx =
            player->posX - this->enemy->posX;

        float dy =
            player->posY - this->enemy->posY;

        //絶対値
        float ax = std::fabs(dx);
        float ay = std::fabs(dy);

        //-------------------------------------------------------------
        //上下方向の攻撃
        //-------------------------------------------------------------
        if (ay >= ax)
        {
            //攻撃範囲外
            if (ay > 48.0f || ax > 32.0f)
            {
                return;
            }

            //下向き
            if (dy >= 0.0f)
            {
                this->enemy->direction =
                    BChara::Direction::Down;
            }
            //上向き
            else
            {
                this->enemy->direction =
                    BChara::Direction::Up;
            }
        }

        //-------------------------------------------------------------
        //左右方向の攻撃
        //-------------------------------------------------------------
        else
        {
            //攻撃範囲外
            if (ax > 48.0f || ay > 32.0f)
            {
                return;
            }

            //右向き
            if (dx >= 0.0f)
            {
                this->enemy->direction =
                    BChara::Direction::Right;
            }
            //左向き
            else
            {
                this->enemy->direction =
                    BChara::Direction::Left;
            }
        }

        //攻撃開始
        this->enemy->StartEnemyAttack();
    }

    //-------------------------------------------------------------------------
    //アイテムの自動使用
    //-------------------------------------------------------------------------
    void Object::CheckItem()
    {
        if (this->enemy == nullptr)
        {
            return;
        }

        //-------------------------------------------------------------
        //アイテムタスクを取得
        //-------------------------------------------------------------
        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName,
            Item::defName
        );

        if (item == nullptr)
        {
            this->autoUseTimer = 0;

            return;
        }

        //-------------------------------------------------------------
        //アイテムを持っていない場合
        //-------------------------------------------------------------
        if (!item->heroHasItem &&
            item->rouletteTimer <= 0)
        {
            this->autoUseTimer = 0;

            return;
        }

        //-------------------------------------------------------------
        //アイテム取得からの時間を計測
        //-------------------------------------------------------------
        if (this->autoUseTimer < 180)
        {
            this->autoUseTimer++;
        }

        //3秒経過していない場合
        if (this->autoUseTimer < 180)
        {
            return;
        }

        //-------------------------------------------------------------
        //ルーレットが終了しているか確認
        //-------------------------------------------------------------
        if (item->rouletteTimer > 0)
        {
            return;
        }

        if (!item->heroHasItem)
        {
            return;
        }

        //-------------------------------------------------------------
        //勇者の現在位置でアイテムを使用
        //-------------------------------------------------------------
        item->UseHeroItem(
            this->enemy->mapX,
            this->enemy->mapY
        );

        //-------------------------------------------------------------
        //アイテムを使用できたらタイマーをリセット
        //-------------------------------------------------------------
        if (!item->heroHasItem)
        {
            this->autoUseTimer = 0;
        }
    }

    //-------------------------------------------------------------------------
    //毎フレーム更新
    //-------------------------------------------------------------------------
    void Object::UpDate()
    {
        //-------------------------------------------------------------
        //ゲームタスクを取得
        //-------------------------------------------------------------
        auto game = ge->GetTask<Game::Object>(
            Game::defGroupName,
            Game::defName
        );

        if (game == nullptr)
        {
            return;
        }

        //ゲームが終了している場合
        if (game->gameEnd)
        {
            return;
        }

        //CPU戦以外ではAIを動かさない
        if (!game->cpuBattle)
        {
            return;
        }

        //-------------------------------------------------------------
        //勇者を取得
        //-------------------------------------------------------------
        if (this->enemy == nullptr)
        {
            this->enemy = ge->GetTask<Enemy::Object>(
                Enemy::defGroupName,
                Enemy::defName
            );
        }

        if (this->enemy == nullptr)
        {
            return;
        }

        //AI操作が無効なら停止
        if (!this->enemy->aiControl)
        {
            return;
        }

        //-------------------------------------------------------------
        //アイテムの自動使用
        //移動中・攻撃中でも毎フレーム確認する
        //-------------------------------------------------------------
        this->CheckItem();

        //-------------------------------------------------------------
        //魔王の位置を取得
        //-------------------------------------------------------------
        Player::Object::SP player =
            ge->GetTask<Player::Object>(
                Player::defGroupName,
                Player::defName
            );

        if (player == nullptr)
        {
            return;
        }

        this->SetPlayerPosition(
            player->mapX,
            player->mapY
        );

        //-------------------------------------------------------------
        //攻撃判断
        //-------------------------------------------------------------
        this->CheckAttack();

        //攻撃中・硬直中は移動しない
        if (!this->enemy->CanMove())
        {
            return;
        }

        //移動中は次の指示を出さない
        if (this->enemy->moving)
        {
            return;
        }

        //-------------------------------------------------------------
        //ドラゴンの飛行中の処理
        //-------------------------------------------------------------
        if (player->IsFlying())
        {
            //魔王が壁や家の上にいる場合
            if (!this->CheckMove(
                this->playerX,
                this->playerY))
            {
                //追跡を中断
                this->chasing = false;

                //通路を巡回する
                this->Patrol();

                this->aiCnt++;

                return;
            }
        }

        //-------------------------------------------------------------
        //魔王との距離
        //-------------------------------------------------------------
        int dx =
            this->playerX - this->enemy->mapX;

        int dy =
            this->playerY - this->enemy->mapY;

        if (dx < 0)
        {
            dx = -dx;
        }

        if (dy < 0)
        {
            dy = -dy;
        }

        //通常の距離
        int dist = dx + dy;

        //-------------------------------------------------------------
        //マップ2ではワープ経路の距離も考慮する
        //-------------------------------------------------------------
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName,
            Board::defName
        );

        if (board != nullptr)
        {
            if (board->mapNumber == 2)
            {
                if (this->CheckMove(
                    this->playerX,
                    this->playerY))
                {
                    if (this->SearchAllRoute())
                    {
                        int routeDistance =
                            this->distance
                            [this->playerY]
                            [this->playerX];

                        //ワープを使う方が近い場合
                        if (routeDistance >= 0 &&
                            routeDistance < dist)
                        {
                            dist = routeDistance;
                        }
                    }
                }
            }
        }

        //-------------------------------------------------------------
        //10マス以内なら追跡
        //-------------------------------------------------------------
        if (dist <= 10)
        {
            this->chasing = true;

            //巡回先を解除
            this->patrolTarget = false;
        }
        else
        {
            this->chasing = false;
        }

        //-------------------------------------------------------------
        //行動を決定
        //-------------------------------------------------------------
        if (this->chasing)
        {
            this->Chase();
        }
        else
        {
            this->Patrol();
        }

        this->aiCnt++;
    }

    //-------------------------------------------------------------------------
    //タスク生成
    //-------------------------------------------------------------------------
    Object::SP Object::Create(bool flagGameEnginePushBack_)
    {
        Object::SP ob = Object::SP(new Object());

        if (ob)
        {
            ob->me = ob;

            if (flagGameEnginePushBack_)
            {
                ge->PushBack(ob);
            }

            if (!ob->B_Initialize())
            {
                ob->Kill();
            }

            return ob;
        }

        return nullptr;
    }

    //-------------------------------------------------------------------------
    //初期化呼び出し
    //-------------------------------------------------------------------------
    bool Object::B_Initialize()
    {
        return this->Initialize();
    }

    //-------------------------------------------------------------------------
    //デストラクタ
    //-------------------------------------------------------------------------
    Object::~Object()
    {
        this->B_Finalize();
    }

    //-------------------------------------------------------------------------
    //終了処理呼び出し
    //-------------------------------------------------------------------------
    bool Object::B_Finalize()
    {
        return this->Finalize();
    }

    //-------------------------------------------------------------------------
    //コンストラクタ
    //-------------------------------------------------------------------------
    Object::Object()
    {
    }
}