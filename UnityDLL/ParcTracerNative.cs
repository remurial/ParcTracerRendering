using System.Runtime.InteropServices;

public static class ParcTracerNative
{
    [StructLayout(LayoutKind.Sequential, Pack = 4)]
    public struct NativeParticle
    {
        public float px, py, pz;
        public float ppx, ppy, ppz;
        public float r, g, b, a;
        public float size;
        public float rotation;
        public float age;
        public float lifetime;
        public uint firstFrame;
    }

    [StructLayout(LayoutKind.Sequential, Pack = 4)]
    public struct NativeVertex
    {
        public float px, py, pz;
        public float u, v;
        public float r, g, b, a;
    }

    [DllImport("ParcTracerRenderingDLL", CallingConvention = CallingConvention.Cdecl)]
    public static extern int ParcTracer_GetVersion();

    [DllImport("ParcTracerRenderingDLL", CallingConvention = CallingConvention.Cdecl)]
    public static extern int ParcTracer_RenderParticles(
        [In] NativeParticle[] particles,
        int particleCount,
        float camRx, float camRy, float camRz,
        float camUx, float camUy, float camUz,
        float camFx, float camFy, float camFz,
        float camVx, float camVy, float camVz,
        int renderMode,
        float maxParticleSize,
        float motionStretch,
        float cameraVelocityStretch,
        float maxStretchRatio,
        [Out] NativeVertex[] outVertices,
        int maxVertices
    );
}