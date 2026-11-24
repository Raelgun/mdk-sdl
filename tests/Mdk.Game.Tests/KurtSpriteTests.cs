using System.Numerics;
using Mdk.Engine.Audio;
using Mdk.Game.Audio;
using Mdk.Game.Collision;
using Mdk.Game.Kurt;

namespace Mdk.Game.Tests;

/// <summary>Kurt's sprite: the rows at and below his feet (the shadow) drawn in front of the floor.</summary>
public class KurtSpriteTests
{
    private static readonly Vector3 Feet = new(100f, 200f, 50f);

    private static readonly AudioDevice Device = new(Output.Muted);

    /// <summary>The follow camera: 8 behind, 6 above.</summary>
    private static readonly Vector3 Eye = Feet + new Vector3(0f, -8f, 6f);

    /// <summary>The shadow's bottom row, 0.6 below the feet on the sprite's plane (facing the eye).</summary>
    private static readonly Vector3 Bottom = Feet - SpriteUp * 0.6f;

    [Theory]
    // Level, and up to the first frame's share: the standing animation.
    [InlineData(0f, null, 0)]
    [InlineData(0.05f, null, 0)]
    [InlineData(-0.15f, null, 0)]
    // K_LOOKD's 12 frames, K_LOOKU's 6, rounded down.
    [InlineData(0.1f, "K_LOOKD", 1)]
    [InlineData(0.5f, "K_LOOKD", 5)]
    [InlineData(1f, "K_LOOKD", 11)]
    [InlineData(-0.5f, "K_LOOKU", 2)]
    [InlineData(-1f, "K_LOOKU", 5)]
    // The automatic pitch alone can go past the limit.
    [InlineData(1.5f, "K_LOOKD", 11)]
    public void TheViewsTiltPicksTheLookFrame(float share, string? name, int frame)
    {
        var pose = KurtSprite.LookPose(share, 6, 12);

        Assert.Equal(name, pose?.Name);
        Assert.Equal(frame, pose?.Frame ?? 0);
    }

    [Fact]
    public void NoLookFramesInTheDataMeansTheStandingAnimation()
    {
        Assert.Null(KurtSprite.LookPose(1f, 0, 0));
        Assert.Null(KurtSprite.LookPose(-1f, 0, 0));
    }

    [Theory]
    [InlineData(0f, 4f, 0f)]
    [InlineData(43f, 4f, 0.5f)]
    [InlineData(86f, 4f, 1f)]
    [InlineData(-32f, 4f, -0.5f)]
    [InlineData(-64f, 4f, -1f)]
    public void TheLookIsAShareOfTheWayToItsLimit(float look, float auto, float share)
    {
        Assert.Equal(share, FollowCamera.LookShare(look, auto), 3);
    }

    [Theory]
    [InlineData(0f)]
    [InlineData(0.5f)]
    public void ShadowStaysAboveTheFloor(float bump)
    {
        var moved = Moved(KurtSprite.Nearer(Depth, null));

        Assert.True(moved.Z > Feet.Z + bump, $"{moved.Z - Feet.Z} under the floor at {bump}");
    }

    [Fact]
    public void ShadowStaysAboveADownhill()
    {
        // The floor falls away from the camera at 30°: higher than the feet between them.
        var slope = MathF.Tan(float.DegreesToRadians(30f));
        float FloorAt(float y) => Feet.Z + (Feet.Y - y) * slope;
        var direction = Bottom - Eye;
        var t = (FloorAt(Eye.Y) - Eye.Z) / (direction.Z + direction.Y * slope);
        var floorDepth = Vector3.Dot(direction * t, Forward);

        var moved = Moved(KurtSprite.Nearer(Depth, floorDepth));

        Assert.True(moved.Z > FloorAt(moved.Y), $"{FloorAt(moved.Y) - moved.Z} under the slope");
    }

    [Fact]
    public void BodyStaysInFrontOfACrest()
    {
        // Kurt has stepped off a flat top onto a slope, 0.3 below the top's plane: the ray to his
        // ankles (0.1 above the feet) meets the top's edge first.
        const float top = 0.3f;
        var ankles = Feet + SpriteUp * 0.1f;
        var direction = ankles - Eye;
        var t = (Feet.Z + top - Eye.Z) / direction.Z;
        Assert.InRange(t, 0f, 1f);

        var moved = Eye + direction * KurtSprite.InFront(Depth, Vector3.Dot(direction * t, Forward));

        Assert.True(moved.Z > Feet.Z + top, $"{Feet.Z + top - moved.Z} under the top");
    }

    /// <summary>damp_animate (0x4646a4) draws K_SIDE unmirrored both ways: the gun stays in his
    /// right hand. Only the demo's left roll is mirrored.</summary>
    [Theory]
    [InlineData(Kurt.Kurt.State.Side, -1f, 1f)]
    [InlineData(Kurt.Kurt.State.Side, 1f, 1f)]
    [InlineData(Kurt.Kurt.State.RollLeft, 0f, -1f)]
    [InlineData(Kurt.Kurt.State.RollRight, 0f, 1f)]
    public void MirrorsOnlyTheLeftRoll(Kurt.Kurt.State state, float strafe, float mirror)
    {
        var kurt = new Kurt.Kurt(new ArenaSpace(), new SoundMixer(Device, _ => null), _ => 1)
        {
            Current = state,
            StrafeSpeed = strafe,
        };

        Assert.Equal(mirror, KurtSprite.Mirror(kurt));
    }

    /// <summary>Issue #20: braking, Kurt flickered. damp_animate (0x4646a4, state 0x32a) plays
    /// K_BSLIDE's 3 frames once and holds the last; the port looped them 10 times a second.</summary>
    [Fact]
    public void TheBrakeHoldsItsLastFrame()
    {
        var animations = (System.Collections.IDictionary)typeof(KurtSprite)
            .GetField("Animations", System.Reflection.BindingFlags.NonPublic | System.Reflection.BindingFlags.Static)!.GetValue(null)!;
        var brake = (System.Runtime.CompilerServices.ITuple)animations[Kurt.Kurt.State.SlideBrake]!;

        Assert.Equal("K_BSLIDE", brake[0]);
        Assert.Equal("Once", brake[1]!.ToString());
    }

    [Fact]
    public void CloseUpStaysInFront() => Assert.InRange(KurtSprite.Nearer(1f, null), 0.1f, 1f);

    private static Vector3 Forward => Vector3.Normalize(Feet - Eye);

    private static Vector3 SpriteUp => Vector3.Normalize(Vector3.UnitZ - Forward * Forward.Z);

    private static float Depth => Vector3.Dot(Feet - Eye, Forward);

    private static Vector3 Moved(float scale) => Eye + (Bottom - Eye) * scale;
}
