#pragma warning(disable:4996)
#pragma once

//-------------------------------------------------------------------
// キャラクター汎用スーパークラス
// 魔王・勇者で共通する処理を管理する
//-------------------------------------------------------------------
#include "GameEngine_Ver3_83.h"
#include <cmath>

class BChara : public BTask
{
public:
    // 勝者
    static int winner;

    // キャラクターの向き
    enum class Direction
    {
        Down,
        Left,
        Right,
        Up
    };

    // 行動状態
    enum class ActionState
    {
        Move,
        Attack,
        Recovery,
        CoolTime
    };

    // 描画情報
    struct DrawInfo
    {
        ML::Box2D draw;
        ML::Box2D src;
        ML::Color color;
    };

    BChara();
    virtual ~BChara();

    //---------------------------------------------------------------
    // 移動関係
    //---------------------------------------------------------------
    ML::Vec2 pos;

    float posX;
    float posY;

    int mapX;
    int mapY;

    int targetX;
    int targetY;

    bool moving;

    float moveSpeed;

    Direction direction;

    // キャラクターの位置を設定
    void SetPosition(int x, int y);

    // 移動方向を設定
    void SetMoveDirection(int dx, int dy);

    // 移動処理
    void Move();

    // 壁判定
    bool CheckWall(int x, int y);

    // 移動速度を変更
    void SetMoveSpeed(float speed);

    //---------------------------------------------------------------
    // ワープ・沼地関係
    //---------------------------------------------------------------

    // ワープ処理
    void Warp_Update();

    // 沼地を移動しているか
    bool IsMovingOnMud();

    // 沼地を考慮した移動速度を取得
    float GetMoveSpeed();

    //---------------------------------------------------------------
    // 行動状態
    //---------------------------------------------------------------
    ActionState actionState;

    int actionTimer;

    int attackTime;
    int recoveryTime;
    int coolTime;

    // 行動状態を変更
    void ChangeActionState(ActionState nextState, int time);

    // 行動状態を更新
    void UpdateActionState();

    // 攻撃開始
    void StartAttack(int time);

    // 攻撃後の硬直
    void StartRecovery();

    // クールタイム開始
    void StartCoolTime();

    // 移動可能か確認
    bool CanMove() const;

    // 攻撃可能か確認
    bool CanAttack() const;

    //---------------------------------------------------------------
    // アニメーション関係
    //---------------------------------------------------------------
    enum class Motion
    {
        Idle,
        Walk,
        Attack
    };

    Motion motion;

    int moveCnt;
    int animCnt;

    // モーションの更新
    bool UpdateMotion(Motion nm_);

    //---------------------------------------------------------------
    // 当たり判定
    //---------------------------------------------------------------
    bool CheckCollision(float x, float y, float size);
};