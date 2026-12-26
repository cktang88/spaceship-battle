// Run at repository root. This probe builds the small transfer table only.
// The scene and lighting adapters merely record which ray would be traced.
#include "../../../src/noise.hpp"
struct Lighting {
    struct SkyStub { V view(V, float) const { return O; } } sky;
    float px = .001f;
};
#include "../../../src/gravity.inl"

static void require(bool ok, const char *message) {
    if (!ok) throw runtime_error(message);
}

// Independent of src/bending.py. Integrate the first integral from infinity
// to the outer turning point u*, then reflect. u = u*(1-x²) removes the
// square-root singularity at closest approach. Factor the cubic to avoid
// subtracting almost equal terms when x is small.
static double scattering(double impact) {
    const double energy = 1 / (6.75 * impact * impact);
    double low = 0, high = 2. / 3;
    for (int i = 0; i < 64; i++) {
        const double a = (low + high) / 2;
        if (a * a * (1 - a) < energy) low = a;
        else high = a;
    }
    const double a = (low + high) / 2;
    constexpr int steps = 8192;
    double half = 0;
    for (int i = 0; i < steps; i++) {
        const double x = (i + .5) / steps;
        const double u = a * (1 - x * x);
        half += 2 * sqrt(a / (a + u - a * a - a * u - u * u));
    }
    return 2 * half / steps - std::acos(-1.);
}

static void angles(const Bending &table) {
    for (auto [lo, hi] : {pair{1.000011, 1.025}, pair{1.025, 7.89}}) {
        double worst = 0;
        for (int i = 0; i <= 512; i++) {
            float b = 1 + (lo - 1) * std::pow((hi - 1) / (lo - 1), i / 512.);
            double err = table.angle(table.coordinate(b)) - scattering(b);
            worst = std::max(worst, std::abs(err));
        }
        cout << "b " << lo << " to " << hi << " max error (rad) " << worst << '\n';
        require(worst < (lo < 1.025 ? .015 : .0006), "deflection curve");
    }
}

static void foreground() {
    Singularity field{10.f * Z, 1.f};
    int inside = 0;
    for (int i = 0; i < 890; i++) {
        float theta = i * DEG / 10;
        V ray(sinf(theta), 0, cosf(theta));
        // Construct the intersection directly with the plane z = 10.
        float plane = 10.f / ray.z;
        require(!field.sees(O, ray, plane - .001f), "foreground cut");
        bool expected = 10 * ray.x < 7.89f;
        require(field.sees(O, ray, plane + .001f) == expected, "aperture bounds");
        inside += expected;
    }
    require(!field.sees(O, -Z, 1e7f), "reversed ray");
    cout << "890 foreground rays preserved, " << inside << " background rays admitted\n";
}

static void captured(const Bending &table) {
    // Shot 42, frame 78, near (453.5,118.5) on the 784 x 328 test gate.
    float k = table.coordinate(.53275845f);
    float phi = 1.52012487f * ((Bending::Height - 1) / (3.1f * PI));
    float inv = table.radial.get(phi, k);
    int completed = 0;
    for (int j = 0; j < 2048; j++) {
        bool past = false;
        for (int i = 0; i < Bending::Height; i++) {
            float u = table.radial.xy(i, j);
            if (past) require(u == 1, "captured ray reopened");
            past |= u >= 1;
        }
        completed += past;
    }
    cout << completed << " captured rows reach the horizon, 42 sample u = " << inv << '\n';
    require(completed > 1900 && inv > .98f, "phantom emitting radius");
}

// Plane tilted very slightly from edge-on. Average through a changing
// texture so individual filaments cannot decide which side is brighter.
static void motion(const Bending &table) {
    V axis = unit(V(0, 1, .01f));
    const float b = 1.55f;
    float totals[2]{}, transmission[2]{};
    for (int side : {0, 1}) {
        V n = side ? -X : X;
        for (int i = 0; i < 128; i++) {
            float t = 1;
            V c = table.annulus(table.coordinate(b), -Z, n, b * table.critical,
                                axis, i * .63f, .005f, 1, ONE, t);
            totals[side] += luma(c);
            transmission[side] = t;
        }
    }
    cout << "approaching/receding luma " << totals[0] / totals[1]
         << ", through " << transmission[0] << ' ' << transmission[1] << '\n';
    require(totals[0] > totals[1] && totals[1] > 0, "reversed Doppler");
    require(transmission[0] > 0 && transmission[0] < 1 &&
            abs(transmission[0] - transmission[1]) < 1e-6f, "disk transmission");
}

// With d = X, n = Z and the disk normal in the XY plane, every azimuth
// sample is identical. Only the projected velocity changes. The red
// component has unit color weight, so it exposes the underlying transfer.
// Compute g from coordinate angular velocity and emitter time dilation,
// independently of the local boost used by the implementation.
static void redshift(const Bending &table) {
    double worst = 0;
    for (float b : {1.55f, 2.15f, 3.7f}) {
        float k = table.coordinate(b), impact = b * table.critical;
        float inv = table.radial.get(.5f * (Bending::Height - 1) / 3.1f, k);
        float r = 1.f / inv;
        require(r >= 3 && r < 15.81f, "outside stable emitting annulus");
        float active = ramp(2.63f, 3.38f, r) * ramp(15.81f, 6.63f, r);
        float angle = -1.26f * logf(r);
        V2 v(cosf(angle), sinf(angle));
        float rad = r * .85f + .068f * n2(v * 5.f);
        float density = std::max(.05f, .91f + .77f * (noise(rad * 48) - .5f)
                                  + .55f * (n2(v * 3.f) - .5f));
        double unshifted = active * std::pow(3.6 / r, 3.78) * density;
        double omega = std::sqrt(.5 / (r * r * r));
        for (float projection : {-.95f, 0.f, .95f}) {
            V axis(sqrtf(1 - sq(projection)), projection, 0);
            float through = 1;
            V c = table.annulus(k, X, Z, impact, axis, 0, .04f, 1, ONE, through);
            double expected = std::sqrt(1 - 1.5 / r) / (1 - omega * impact * projection);
            double measured = std::cbrt(c.r / unshifted);
            worst = std::max(worst, std::abs(expected - measured));
        }
    }
    cout << "9 shift factors, max absolute error " << worst << '\n';
    require(worst < .0001, "circular orbit redshift");
}

// Shot 40 opening, in km relative to the intake. Fixtures from the 286 s
// row in design/engineering/positions.csv and both camera records. Test
// only the silhouetting light from the intake, without drawing the fleet.
static void descent(const Bending &table) {
    constexpr float t = 286;
    V mouth(27, -7.8f, .2f);
    V c = V(20.18556404f, 3.884641409f, 5.672040462f) - mouth;
    V forward(.6699438691f, -.6915632486f, -.2700286508f);
    V normal = unit(V(-.336f + .048f * sinf(.36f * t), 1, .16f));
    Singularity lens{O, 1.753f, normal, .901f, (t - 198) * 2.56f};
    auto dark = [](V, V, float, float){return O;};
    for (int camera : {0, 1}) {
        V eye = (camera ? V(9.82f, 18.52f, 19.4f) : V(9.148f, 1.29f, 38.663f)) - mouth;
        Lighting light;
        light.px = 2 * tanf((camera ? 77.31f : 64.17f) * DEG * .5f) / 1088.f;
        for (float s : {0.f, 2.f}) {
            V p = c + forward * s;
            V across = unit(cross(forward, p - eye));
            float y = 0;
            for (int j = -2; j <= 2; j++) {
                V d = unit(p + across * (.27f * j) - eye);
                if (lens.sees(eye, d, 1e7f)) {
                    y += luma(lens.trace(light, table, eye, d, 1e7f, dark, 0, 0)) / 5;
                }
            }
            cout << "40 opening, camera " << camera << " at +" << s
                 << " km, mean disk luminance " << y << '\n';
            require(camera ? y > .03f : y < .0001f, "carrier contrast");
        }
    }
}

// Shot 43 camera curve at shutter center without camera noise, in the
// aperture's frame. The Edda center is in planetary radii.
static void limb(const Bending &table, int frame) {
    float u = (frame + .5f) / 192;
    V eye(-.97f + 2.36f * u, 4.728f - 2.526f * u, 14.49f + .217f * u);
    V aim(-1.62f + 1.17f * u, 2.047f - 1.76f * sc(u), .32f);
    V f = unit(aim - eye);
    V right = unit(cross(f, rot(f, DEG * (23.41f - 7.53f * u)) * Y));
    V up = cross(right, f);
    Lighting light;
    light.px = 2.f * tanf((62.42f - 6.45f * u) * DEG * .5f) / 784;
    Singularity field{O, 1.753f};
    V edda = unit(V(-.185f, -.373f, -.906f)) * 2.49f;
    auto hit = [&](float x) {
        V d = unit(f + ((x - 392.f) * right - 76.f * up) * light.px);
        V out(0);
        auto record = [&](V base, V r, float, float) {
            require(abs(dot(base, unit(eye))) < .0001f, "second ray origin");
            out = r;
            return O;
        };
        require(field.sees(eye, d, 1e7f), "limb outside field");
        field.trace(light, table, eye, d, 1e7f, record, 0, 0);
        require(dot(edda, out) > 0, "limb behind observer");
        return length(cross(edda, out)) < 1;
    };
    float a = 590, b = 648;
    require(hit(a) != hit(b), "expected Edda limb");
    bool left = hit(a);
    for (int i = 0; i < 16; i++) {
        float x = (a + b) / 2;
        if (hit(x) == left) a = x;
        else b = x;
    }
    float x = (a+b)/2;
    cout << "43 frame " << frame << " Edda limb at y = 240, x = " << x
         << " (1088 x 456 gate, y = 333.47, x = " << x * 1088 / 784 << ")\n";
    if (frame == 47 || frame == 96) {
        float observed = frame == 47 ? 858.5f : 843.5f;
        require(abs(x * 1088 / 784 - observed) < 1, "B48 Edda contact");
    }
}

int main() {
    cout << setprecision(8);
    Bending table;
    table.create();
    foreground();
    angles(table);
    captured(table);
    motion(table);
    redshift(table);
    descent(table);
    for (int frame : {47, 60, 70, 80, 90, 96}) limb(table, frame);
    return 0;
}
