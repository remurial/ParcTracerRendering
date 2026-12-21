using System;
using System.Runtime.InteropServices;

class Program
{
    static int Main()
    {
        Console.WriteLine("=== ParcTracerNative C# -> C++ DLL Test ===");

        // 1. Version check
        int ver = ParcTracerNative.ParcTracer_GetVersion();
        Console.WriteLine("[1] Version = " + ver + " (expected 1)");
        if (ver != 1) { Console.WriteLine("FAIL: wrong version"); return 1; }

        // 2. One particle, Billboard mode
        var particles = new ParcTracerNative.NativeParticle[1];
        particles[0] = new ParcTracerNative.NativeParticle
        {
            px = 0f, py = 0f, pz = 0f,
            ppx = 0f, ppy = 0f, ppz = 0f,
            r = 1f, g = 0.5f, b = 0.25f, a = 0.8f,
            size = 2.0f,
            rotation = 0f,
            age = 0.5f,
            lifetime = 1.0f,
            firstFrame = 0
        };

        var vertices = new ParcTracerNative.NativeVertex[4];

        int count = ParcTracerNative.ParcTracer_RenderParticles(
            particles, particles.Length,
            1f, 0f, 0f,   // camera right
            0f, 1f, 0f,   // camera up
            0f, 0f, 1f,   // camera forward
            0f, 0f, 0f,   // camera velocity
            0,            // renderMode: Billboard
            100f,         // maxParticleSize
            0f,           // motionStretch
            0f,           // cameraVelocityStretch
            4f,           // maxStretchRatio
            vertices, vertices.Length
        );

        Console.WriteLine("[2] Billboard vertex count = " + count + " (expected 4)");
        if (count != 4) { Console.WriteLine("FAIL: expected 4 vertices"); return 2; }

        float[] expX = { -1f,  1f, 1f, -1f };
        float[] expY = { -1f, -1f, 1f,  1f };
        float[] expU = {  0f,  1f, 1f,  0f };
        float[] expV = {  0f,  0f, 1f,  1f };

        bool ok = true;
        for (int i = 0; i < 4; i++)
        {
            var v = vertices[i];
            Console.WriteLine(string.Format(
                "    v{0}: pos=({1:F2},{2:F2},{3:F2}) uv=({4:F2},{5:F2}) rgba=({6:F2},{7:F2},{8:F2},{9:F2})",
                i, v.px, v.py, v.pz, v.u, v.v, v.r, v.g, v.b, v.a));

            if (Math.Abs(v.px - expX[i]) > 1e-4f || Math.Abs(v.py - expY[i]) > 1e-4f || Math.Abs(v.pz) > 1e-4f) ok = false;
            if (Math.Abs(v.u - expU[i]) > 1e-4f || Math.Abs(v.v - expV[i]) > 1e-4f) ok = false;
            if (Math.Abs(v.r - 1f) > 1e-4f || Math.Abs(v.g - 0.5f) > 1e-4f || Math.Abs(v.b - 0.25f) > 1e-4f || Math.Abs(v.a - 0.8f) > 1e-4f) ok = false;
        }

        if (!ok) { Console.WriteLine("FAIL: vertex positions/UV/color mismatch"); return 3; }
        Console.WriteLine("[3] Vertices, UV and colors match expected values - OK");

        // 3. StretchedBillboard check (motion = +2 along X -> stretch ratio 1+2=3, length +-3)
        particles[0].ppx = -2f; // position(0) - previous(-2) = +2 velocity
        count = ParcTracerNative.ParcTracer_RenderParticles(
            particles, 1,
            1f, 0f, 0f,
            0f, 1f, 0f,
            0f, 0f, 1f,
            0f, 0f, 0f,
            1,      // renderMode: StretchedBillboard
            100f,
            1.0f,   // motionStretch
            0f,
            4.0f,   // maxStretchRatio
            vertices, vertices.Length
        );

        float maxAbsX = 0f;
        for (int i = 0; i < count; i++)
        {
            float ax = Math.Abs(vertices[i].px);
            if (ax > maxAbsX) maxAbsX = ax;
        }
        Console.WriteLine("[4] StretchedBillboard count = " + count + ", max |X| = " + maxAbsX.ToString("F2") + " (expected 4, 3.00)");
        if (count != 4 || Math.Abs(maxAbsX - 3.0f) > 1e-3f) { Console.WriteLine("FAIL: stretched geometry mismatch"); return 4; }

        // 4. Empty input check
        int zeroCount = ParcTracerNative.ParcTracer_RenderParticles(
            new ParcTracerNative.NativeParticle[0], 0,
            1f, 0f, 0f, 0f, 1f, 0f, 0f, 0f, 1f, 0f, 0f, 0f,
            0, 100f, 0f, 0f, 4f,
            new ParcTracerNative.NativeVertex[4], 4
        );
        Console.WriteLine("[5] Empty input vertex count = " + zeroCount + " (expected 0)");
        if (zeroCount != 0) { Console.WriteLine("FAIL: empty input must return 0"); return 5; }

        // 5. Invalid particle (size <= 0) must be skipped
        particles[0].size = 0f;
        int invalidCount = ParcTracerNative.ParcTracer_RenderParticles(
            particles, 1,
            1f, 0f, 0f, 0f, 1f, 0f, 0f, 0f, 1f, 0f, 0f, 0f,
            0, 100f, 0f, 0f, 4f,
            vertices, vertices.Length
        );
        Console.WriteLine("[6] Invalid size (0) vertex count = " + invalidCount + " (expected 0)");
        if (invalidCount != 0) { Console.WriteLine("FAIL: invalid particle not skipped"); return 6; }

        Console.WriteLine("=== ALL TESTS PASSED ===");
        return 0;
    }
}