using System;
using System.Numerics;
using System.Xml.Serialization;
using Nexus.Managed;


// 通常のクラスです。Component登録は行いません。
internal static class PlayerRotate
{
    
    public static void FaceDirection(Entity entity,Vector3 direction)
    {
        //　directionから方向を取得して回転させる
        if(!direction.Equals(Vector3.Zero))
        {

            //　回転を取得
            var rotation = Quaternion.CreateFromAxisAngle(Vector3.UnitY, 
            (float)Math.Atan2(-direction.X, -direction.Z));

            //　EntityのTransformを取得して回転を設定する
            if(entity.TryGetTransform(out var transform))
            {
                transform.Rotation = rotation;
                entity.Transform = transform;
            }

        }
        else
        {
            return;
        }

    }

}
