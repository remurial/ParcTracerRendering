using UnityEngine;

public class ParticleEffectsController : MonoBehaviour
{
    public enum EffectKind { Fire, Smoke, Rain, Snow }

    private ParticleSystem firePs, smokePs, rainPs, snowPs;

    void Start()
    {
        Texture2D tex = ParcTracerParticleRenderer.CreateSoftCircleTexture();

        firePs  = CreateEffect("Fire",  new Vector3(-4.5f, 0f, 0f), EffectKind.Fire,  tex);
        smokePs = CreateEffect("Smoke", new Vector3(-1.5f, 0f, 0f), EffectKind.Smoke, tex);
        rainPs  = CreateEffect("Rain",  new Vector3( 1.5f, 0f, 0f), EffectKind.Rain,  tex);
        snowPs  = CreateEffect("Snow",  new Vector3( 4.5f, 0f, 0f), EffectKind.Snow,  tex);

        PlayAll();
    }

    ParticleSystem CreateEffect(string name, Vector3 localPos, EffectKind kind, Texture2D tex)
    {
        var go = new GameObject(name);
        go.transform.SetParent(transform, false);
        go.transform.localPosition = localPos;

        var ps = go.AddComponent<ParticleSystem>();
        var main = ps.main;
        main.loop = true;
        main.playOnAwake = false;
        main.simulationSpace = ParticleSystemSimulationSpace.Local;
        main.startRotation = new ParticleSystem.MinMaxCurve(0f, Mathf.PI * 2f);

        var em = ps.emission;
        var sh = ps.shape;
        var col = ps.colorOverLifetime;
        col.enabled = true;
        var sol = ps.sizeOverLifetime;
        sol.enabled = true;
        var vel = ps.velocityOverLifetime;

        var rend = go.AddComponent<ParcTracerParticleRenderer>();
        rend.softTexture = tex;

        switch (kind)
        {
            case EffectKind.Fire:
                main.startLifetime = new ParticleSystem.MinMaxCurve(0.6f, 1.1f);
                main.startSpeed = new ParticleSystem.MinMaxCurve(1.2f, 2.2f);
                main.startSize = new ParticleSystem.MinMaxCurve(0.35f, 0.7f);
                main.maxParticles = 400;
                em.rateOverTime = 45f;
                sh.shapeType = ParticleSystemShapeType.Cone;
                sh.angle = 15f;
                sh.radius = 0.25f;
                col.color = new ParticleSystem.MinMaxGradient(MakeGradient(
                    new[] {
                        new GradientColorKey(new Color(1f, 0.9f, 0.4f), 0f),
                        new GradientColorKey(new Color(1f, 0.4f, 0.05f), 0.5f),
                        new GradientColorKey(new Color(0.3f, 0.05f, 0f), 1f)
                    },
                    new[] {
                        new GradientAlphaKey(0.9f, 0f),
                        new GradientAlphaKey(0.8f, 0.4f),
                        new GradientAlphaKey(0f, 1f)
                    }));
                sol.size = new ParticleSystem.MinMaxCurve(1f, new AnimationCurve(
                    new Keyframe(0f, 0.5f), new Keyframe(0.5f, 1f), new Keyframe(1f, 0.2f)));
                rend.renderMode = 0;
                break;

            case EffectKind.Smoke:
                main.startLifetime = new ParticleSystem.MinMaxCurve(2f, 3.5f);
                main.startSpeed = new ParticleSystem.MinMaxCurve(0.5f, 1f);
                main.startSize = new ParticleSystem.MinMaxCurve(0.5f, 0.9f);
                main.maxParticles = 200;
                em.rateOverTime = 15f;
                sh.shapeType = ParticleSystemShapeType.Cone;
                sh.angle = 12f;
                sh.radius = 0.3f;
                col.color = new ParticleSystem.MinMaxGradient(MakeGradient(
                    new[] {
                        new GradientColorKey(new Color(0.4f, 0.4f, 0.4f), 0f),
                        new GradientColorKey(new Color(0.25f, 0.25f, 0.25f), 1f)
                    },
                    new[] {
                        new GradientAlphaKey(0f, 0f),
                        new GradientAlphaKey(0.45f, 0.2f),
                        new GradientAlphaKey(0f, 1f)
                    }));
                sol.size = new ParticleSystem.MinMaxCurve(1f, new AnimationCurve(
                    new Keyframe(0f, 0.5f), new Keyframe(1f, 1.8f)));
                rend.renderMode = 0;
                break;

            case EffectKind.Rain:
                main.startLifetime = new ParticleSystem.MinMaxCurve(0.7f, 1.0f);
                main.startSpeed = new ParticleSystem.MinMaxCurve(0f);
                main.startSize = new ParticleSystem.MinMaxCurve(0.06f, 0.12f);
                main.maxParticles = 2000;
                em.rateOverTime = 500f;
                sh.shapeType = ParticleSystemShapeType.Box;
                sh.scale = new Vector3(3f, 0.1f, 2f);
                sh.position = new Vector3(0f, 6f, 0f);
                vel.enabled = true;
                vel.space = ParticleSystemSimulationSpace.Local;
                vel.x = new ParticleSystem.MinMaxCurve(0f);
                vel.y = new ParticleSystem.MinMaxCurve(-10f);
                vel.z = new ParticleSystem.MinMaxCurve(0f);
                col.color = new ParticleSystem.MinMaxGradient(MakeGradient(
                    new[] {
                        new GradientColorKey(new Color(0.7f, 0.85f, 1f), 0f),
                        new GradientColorKey(new Color(0.7f, 0.85f, 1f), 1f)
                    },
                    new[] {
                        new GradientAlphaKey(0.65f, 0f),
                        new GradientAlphaKey(0.45f, 1f)
                    }));
                sol.size = new ParticleSystem.MinMaxCurve(1f);
                rend.renderMode = 1;
                rend.motionStretch = 8f;
                rend.maxStretchRatio = 4f;
                break;

            case EffectKind.Snow:
                main.startLifetime = new ParticleSystem.MinMaxCurve(4f, 6f);
                main.startSpeed = new ParticleSystem.MinMaxCurve(0.1f, 0.3f);
                main.startSize = new ParticleSystem.MinMaxCurve(0.08f, 0.16f);
                main.maxParticles = 1000;
                em.rateOverTime = 80f;
                sh.shapeType = ParticleSystemShapeType.Box;
                sh.scale = new Vector3(3f, 0.1f, 2f);
                sh.position = new Vector3(0f, 6f, 0f);
                vel.enabled = true;
                vel.space = ParticleSystemSimulationSpace.Local;
                vel.x = new ParticleSystem.MinMaxCurve(-0.3f, 0.3f);
                vel.y = new ParticleSystem.MinMaxCurve(-1.0f);
                vel.z = new ParticleSystem.MinMaxCurve(-0.2f, 0.2f);
                col.color = new ParticleSystem.MinMaxGradient(MakeGradient(
                    new[] {
                        new GradientColorKey(Color.white, 0f),
                        new GradientColorKey(Color.white, 1f)
                    },
                    new[] {
                        new GradientAlphaKey(0.9f, 0f),
                        new GradientAlphaKey(0.6f, 1f)
                    }));
                sol.size = new ParticleSystem.MinMaxCurve(1f);
                rend.renderMode = 0;
                break;
        }

        return ps;
    }

    Gradient MakeGradient(GradientColorKey[] colors, GradientAlphaKey[] alphas)
    {
        var g = new Gradient();
        g.SetKeys(colors, alphas);
        return g;
    }

    public void PlayAll()
    {
        firePs.Play();
        smokePs.Play();
        rainPs.Play();
        snowPs.Play();
    }

    public void StopAll()
    {
        firePs.Stop(true, ParticleSystemStopBehavior.StopEmitting);
        smokePs.Stop(true, ParticleSystemStopBehavior.StopEmitting);
        rainPs.Stop(true, ParticleSystemStopBehavior.StopEmitting);
        snowPs.Stop(true, ParticleSystemStopBehavior.StopEmitting);
    }

    void Toggle(ParticleSystem ps)
    {
        if (ps.isPlaying) ps.Stop(true, ParticleSystemStopBehavior.StopEmitting);
        else ps.Play();
    }

    void Update()
    {
        if (Input.GetKeyDown(KeyCode.Space))
        {
            if (firePs.isPlaying) StopAll();
            else PlayAll();
        }
        if (Input.GetKeyDown(KeyCode.Alpha1)) Toggle(firePs);
        if (Input.GetKeyDown(KeyCode.Alpha2)) Toggle(smokePs);
        if (Input.GetKeyDown(KeyCode.Alpha3)) Toggle(rainPs);
        if (Input.GetKeyDown(KeyCode.Alpha4)) Toggle(snowPs);
    }

    void OnGUI()
    {
        if (GUI.Button(new Rect(10, 10, 140, 30), "Play All (Space)")) PlayAll();
        if (GUI.Button(new Rect(10, 45, 140, 30), "Stop All (Space)")) StopAll();
        if (GUI.Button(new Rect(10, 85, 140, 30), "Fire (1)")) Toggle(firePs);
        if (GUI.Button(new Rect(10, 120, 140, 30), "Smoke (2)")) Toggle(smokePs);
        if (GUI.Button(new Rect(10, 155, 140, 30), "Rain (3)")) Toggle(rainPs);
        if (GUI.Button(new Rect(10, 190, 140, 30), "Snow (4)")) Toggle(snowPs);
    }
}