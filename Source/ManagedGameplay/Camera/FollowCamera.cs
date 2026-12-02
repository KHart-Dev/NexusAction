using Nexus.Managed;
using System;
using System.ComponentModel;
using System.Numerics;

namespace NexusGameScripts.MManagedGameplay;

[ScriptType("ManagedGameplay.behaviours.FollowCamera")]
public sealed class FollowCamera : ScriptBehaviour
{
    //--------- property ---------------------------------------------

    // 追尾対象
    [Expose(Id = "target", Label = "Target")]
    public EntityReference Target { get; set; }

    // プレイヤーからの相対位置
    [Expose(Id = "offset", Label = "Offset")]
    public Vector3 Offset { get; set; } = new Vector3(0, 5, 10);

    // 位置の追従速度
    [Expose(Id = "followSpeed", Label = "Follow Speed")]
    public float FollowSpeed { get; set; } = 5.0f;

    // 回転の追従速度
    [Expose(Id = "rotationSpeed", Label = "Rotation Speed")]
    public float RotationSpeed { get; set; } = 8.0f;

    // プレイヤーを注視する高さ
    [Expose(Id = "lookHeight", Label = "Look Height")]
    public float LookHeight { get; set; } = 1.5f;

    //--------- method -----------------------------------------------

    protected override void OnUpdate(float deltaTime)
    {
        // 追従対象を取得
        var target = Target.Resolve(World);

        if (target == null ||
            !target.TryGetTransform(out var targetTransform))
        {
            return;
        }

        // カメラ自身のTransformを取得
        if (!Entity.TryGetTransform(out var cameraTransform))
        {
            return;
        }

        //============================================================
        // 位置の更新
        //============================================================

        // プレイヤーの回転に合わせてオフセットを回転
        Vector3 rotatedOffset = Vector3.Transform(
            Offset,
            targetTransform.Rotation
        );

        // カメラの目標位置
        Vector3 desiredPosition =
            targetTransform.Translation + rotatedOffset;

        // 位置の補間係数
        float positionT =
            1.0f - (float)Math.Exp(-FollowSpeed * deltaTime);

        // 現在位置から目標位置へ補間
        cameraTransform.Translation = Vector3.Lerp(
            cameraTransform.Translation,
            desiredPosition,
            positionT
        );

        //============================================================
        // 回転の更新
        //============================================================

        // プレイヤーの注視点
        Vector3 lookPosition =
            targetTransform.Translation +
            Vector3.UnitY * LookHeight;

        // カメラからプレイヤーへの方向
        Vector3 lookDirection =
            lookPosition - cameraTransform.Translation;

        // ゼロベクトル対策
        if (lookDirection.LengthSquared() > 0.000001f)
        {
            // 方向を正規化
            lookDirection = Vector3.Normalize(lookDirection);

            // カメラの目標回転
            Quaternion desiredRotation = GameMath.LookRotation(
                lookDirection,
                Vector3.UnitY
            );

            // 回転の補間係数
            float rotationT =
                1.0f - (float)Math.Exp(-RotationSpeed * deltaTime);

            // 現在の回転から目標回転へ補間
            cameraTransform.Rotation = Quaternion.Slerp(
                cameraTransform.Rotation,
                desiredRotation,
                rotationT
            );
        }

        //============================================================
        // Transformの反映
        //============================================================

        Entity.Transform = cameraTransform;
    }
}