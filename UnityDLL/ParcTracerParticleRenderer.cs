using UnityEngine;
using UnityEngine.Rendering;

[RequireComponent(typeof(ParticleSystem))]
public class ParcTracerParticleRenderer : MonoBehaviour
{
    public int renderMode = 0; // 0 = Billboard, 1 = StretchedBillboard
    public float maxParticleSize = 100f;
    public float motionStretch = 0f;
    public float cameraVelocityStretch = 0f;
    public float maxStretchRatio = 4f;
    public Texture2D softTexture;

    private ParticleSystem ps;
    private ParticleSystem.Particle[] unityParticles;
    private ParcTracerNative.NativeParticle[] nativeParticles;
    private ParcTracerNative.NativeVertex[] nativeVertices;

    private Mesh mesh;
    private Vector3[] meshVerts;
    private Vector2[] meshUvs;
    private Color[] meshColors;
    private int[] meshTris;

    private Camera cam;
    private Vector3 lastCamPos;
    private Vector3 camVelocity;

    void Start()
    {
        ps = GetComponent<ParticleSystem>();

        var psr = GetComponent<ParticleSystemRenderer>();
        if (psr != null) psr.enabled = false;

        int maxParticles = Mathf.Max(1, ps.main.maxParticles);
        unityParticles = new ParticleSystem.Particle[maxParticles];
        nativeParticles = new ParcTracerNative.NativeParticle[maxParticles];
        nativeVertices = new ParcTracerNative.NativeVertex[maxParticles * 4];

        meshVerts = new Vector3[maxParticles * 4];
        meshUvs = new Vector2[maxParticles * 4];
        meshColors = new Color[maxParticles * 4];
        meshTris = new int[maxParticles * 6];

        for (int i = 0; i < maxParticles; i++)
        {
            int v = i * 4;
            int t = i * 6;
            meshTris[t + 0] = v + 0;
            meshTris[t + 1] = v + 1;
            meshTris[t + 2] = v + 2;
            meshTris[t + 3] = v + 0;
            meshTris[t + 4] = v + 2;
            meshTris[t + 5] = v + 3;
        }

        var mf = GetComponent<MeshFilter>();
        if (mf == null) mf = gameObject.AddComponent<MeshFilter>();
        var mr = GetComponent<MeshRenderer>();
        if (mr == null) mr = gameObject.AddComponent<MeshRenderer>();

        mesh = new Mesh();
        mesh.MarkDynamic();
        mesh.indexFormat = IndexFormat.UInt16;
        mesh.bounds = new Bounds(Vector3.zero, Vector3.one * 1000f);
        mf.mesh = mesh;

        Shader shader = Shader.Find("Sprites/Default");
        if (shader == null) shader = Shader.Find("Particles/Standard Unlit");
        if (shader == null) shader = Shader.Find("Unlit/Transparent");

        var mat = new Material(shader);
        mat.mainTexture = softTexture != null ? softTexture : CreateSoftCircleTexture();
        mr.sharedMaterial = mat;
        mr.shadowCastingMode = ShadowCastingMode.Off;
        mr.receiveShadows = false;

        cam = Camera.main;
        if (cam != null) lastCamPos = cam.transform.position;
    }

    public static Texture2D CreateSoftCircleTexture(int size = 64)
    {
        var tex = new Texture2D(size, size, TextureFormat.RGBA32, false);
        var pixels = new Color[size * size];
        float c = (size - 1) * 0.5f;
        float r = size * 0.5f;
        for (int y = 0; y < size; y++)
        {
            for (int x = 0; x < size; x++)
            {
                float dx = x - c;
                float dy = y - c;
                float d = Mathf.Sqrt(dx * dx + dy * dy) / r;
                float a = Mathf.Clamp01(1f - d);
                a *= a;
                pixels[y * size + x] = new Color(1f, 1f, 1f, a);
            }
        }
        tex.SetPixels(pixels);
        tex.Apply();
        return tex;
    }

    void LateUpdate()
    {
        if (ps == null || mesh == null) return;
        if (cam == null)
        {
            cam = Camera.main;
            if (cam == null) return;
        }

        Vector3 curPos = cam.transform.position;
        if (Time.deltaTime > 0f)
            camVelocity = (curPos - lastCamPos) / Time.deltaTime;
        lastCamPos = curPos;

        int count = ps.GetParticles(unityParticles);
        if (count <= 0)
        {
            mesh.Clear();
            return;
        }

        float dt = Time.deltaTime;
        for (int i = 0; i < count; i++)
        {
            var up = unityParticles[i];
            Color32 col = up.GetCurrentColor(ps);
            Vector3 vel = up.velocity;
            Vector3 pos = up.position;

            nativeParticles[i] = new ParcTracerNative.NativeParticle
            {
                px = pos.x, py = pos.y, pz = pos.z,
                ppx = pos.x - vel.x * dt,
                ppy = pos.y - vel.y * dt,
                ppz = pos.z - vel.z * dt,
                r = col.r / 255f,
                g = col.g / 255f,
                b = col.b / 255f,
                a = col.a / 255f,
                size = up.GetCurrentSize(ps),
                rotation = up.rotation * Mathf.Deg2Rad,
                age = up.totalLifetime - up.remainingLifetime,
                lifetime = up.totalLifetime,
                firstFrame = 0
            };
        }

        Vector3 lRight = transform.InverseTransformDirection(cam.transform.right);
        Vector3 lUp = transform.InverseTransformDirection(cam.transform.up);
        Vector3 lFwd = transform.InverseTransformDirection(cam.transform.forward);
        Vector3 lVel = transform.InverseTransformDirection(camVelocity);

        int vertexCount = ParcTracerNative.ParcTracer_RenderParticles(
            nativeParticles, count,
            lRight.x, lRight.y, lRight.z,
            lUp.x, lUp.y, lUp.z,
            lFwd.x, lFwd.y, lFwd.z,
            lVel.x, lVel.y, lVel.z,
            renderMode, maxParticleSize,
            motionStretch, cameraVelocityStretch, maxStretchRatio,
            nativeVertices, nativeVertices.Length
        );

        if (vertexCount <= 0)
        {
            mesh.Clear();
            return;
        }

        int usedParticles = vertexCount / 4;
        for (int i = 0; i < vertexCount; i++)
        {
            var v = nativeVertices[i];
            meshVerts[i] = new Vector3(v.px, v.py, v.pz);
            meshUvs[i] = new Vector2(v.u, v.v);
            meshColors[i] = new Color(v.r, v.g, v.b, v.a);
        }

        mesh.Clear();
        mesh.SetVertices(meshVerts, 0, vertexCount);
        mesh.SetUVs(0, meshUvs, 0, vertexCount);
        mesh.SetColors(meshColors, 0, vertexCount);
        mesh.SetTriangles(meshTris, 0, usedParticles * 6, 0);
        mesh.bounds = new Bounds(Vector3.zero, Vector3.one * 1000f);
    }
}