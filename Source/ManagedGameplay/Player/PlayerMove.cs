using Nexus.Managed;
using System.ComponentModel;
using System.Numerics;
using System.Runtime.Versioning;

namespace NexusGameScripts.MManagedGameplay;

// エディタで関連付けたEntityに対するゲーム処理です。クラス名とファイル名は揃えてください。
// ScriptTypeのIDは保存済みシーンとの関連付けに使います。名前を変える場合もIDは維持します。
[ScriptType("ManagedGameplay.behaviours.PlayerMove")]
public sealed class PlayerMove : ScriptBehaviour
{

    // Property ===========================================//
    // 移動速度
    [Expose(Id = "moveSpeed",Label = "MoveSpeed")]
    public float MoveSpeed{get;set;} = 5.0f;
    
    // animationのためのコンポーネント
    private const string MovingParameter = "Moving";
    private const string SpeedParameter = "Speed";
    private SkeletalAnimation? locomotion;
    private bool? wasMoving;
    private float? lastAnimationSpeed;

    // 移動方向のためのカメラ
    [Expose(Id = "cameraEntity",Label = "CameraEntity")]
    public EntityReference CameraEntity {get;set;}

    [Header("Debug")]
    // 中心の高さ
    [Expose(Id = "CenterHeight")]
    public float CenterHeight{get; set;} = 0.5f;

    [Expose(Id = "DebugLineRaito")]
    public float ScaleRaito{get;set;} = 0.2f;


    //  Method ===========================================//
    
    // 開始時処理
    protected override void OnCreate()
    {
        Entity.TryGetComponent(out locomotion);
    }

    // 有効な間、ゲーム更新ごとに呼ばれます。Pause中は呼ばれません。
    // deltaTimeは前回の更新からのゲーム時間（秒）です。移動量は「毎秒の速度 * deltaTime」で計算します。
    protected override void OnUpdate(float deltaTime)
    {
        var actions = World.ReadActions();
        var move = actions.Vector2("PlayerMove");

       if(!Entity.TryGetTransform(out var transform))
        {
            return;
        }

        //============================================================
        // カメラ
        //============================================================
        // カメラのEntityを取得
        var camera = CameraEntity.Resolve(World);

        // EntityとTransformの有効性を確認
        if (camera == null ||
            !camera.TryGetTransform(out var cameraTransform))
        {
            Debug.LogWarning("Camera is invalid.");
            return;
        }

        // カメラの前方ベクトルを取得
        Vector3 cameraForward = Vector3.Normalize(Vector3.Transform(Vector3.UnitZ, cameraTransform.Rotation));
        // y成分を除去
        cameraForward.Y = 0;

        Vector3 cameraRight = Vector3.Cross( Vector3.UnitY,cameraForward);

        // ゼロベクトルチェック
        if (cameraForward.LengthSquared() < 0.0001f)
        {
            Debug.LogWarning("Camera forward vector is too small.");
            return;
        }

        //正規化
        cameraForward = Vector3.Normalize(cameraForward);

        //============================================================
        // 位置の更新
        //============================================================
        //　移動方向を取得して移動している場合フラグを立てる
        Vector3 direction = cameraForward * move.Y +cameraRight * move.X;
        bool hasDirection = direction.LengthSquared() > 0.000001f;

       // 斜め移動時の速度増加を防止
        if (direction.LengthSquared() > 1.0f)
        {
            direction = Vector3.Normalize(direction);
        }

        // 移動処理
        transform.Translation +=
            direction * MoveSpeed * deltaTime;

        Entity.Transform = transform;

        //============================================================
        // 回転
        //============================================================
        if(hasDirection)
        {
            PlayerRotate.FaceDirection(Entity, direction);
        }

        //============================================================
        // アニメーション
        //============================================================
        UpdateMoveAnimation(hasDirection);

        //============================================================
        // Debug描画
        //============================================================
        DrawMoveVector(Entity.WorldPosition,direction,MoveSpeed);
    }

    private void UpdateMoveAnimation(bool isMoving)
    {
        if (locomotion == null)
        {
            return;
        }

        float speed = isMoving ? MoveSpeed : 0f;
        if (lastAnimationSpeed != speed)
        {
            locomotion.SetFloat(SpeedParameter, speed);
            lastAnimationSpeed = speed;
        }

        if (wasMoving != isMoving)
        {
            locomotion.SetBool(MovingParameter, isMoving);
            wasMoving = isMoving;
        }
    }

    private void DrawMoveVector(Vector3 position,Vector3 dir,float speed)
    {
        //============================================================
        // 取得した方向にベクトルを可視化
        //============================================================

        // 始点と終点
        Vector3 start = new Vector3 (position.X,position.Y + CenterHeight , position.Z);
        
        // 長さはspeedでスケールする
        Vector3 end = start + dir * speed * ScaleRaito;
        // 色は黄色
        Vector4 color = new Vector4(1.0f,1.0f,0.0f,1.0f);

        //　方向を描画
        Debug.DrawLine(start,end,color);
    }
}
