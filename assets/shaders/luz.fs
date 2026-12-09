#version 330

in vec3 fragPosition;
in vec2 fragTexCoord;
in vec3 fragNormal;
in vec4 fragColor;

uniform sampler2D texture0;   // la textura que activa rlSetTexture (o una blanca)
uniform vec3 viewPos;         // posicion de la camara
uniform int  dosCaras;        // 1 = voltear la normal hacia la camara, 0 = usarla tal cual

// Luz 1: global (direccional + ambiental)
uniform vec3 luzDir;          // direccion en que VIAJAN los rayos
uniform vec3 luzColor;
uniform vec3 ambiente;

// Luz 2: spotlight
uniform vec3  spotPos;        // donde esta el foco
uniform vec3  spotDir;        // hacia donde apunta (longitud 1)
uniform vec3  spotColor;
uniform float spotInterior;   // coseno del angulo interior del cono
uniform float spotExterior;   // coseno del angulo exterior del cono

// Propiedades del material actual 
uniform float matDifuso;      // Que tanta luz difusa refleja la superficie (0.0 a 1.0)
uniform float matEspecular;   // Intensidad del brillo/reflejo (0.0 = mate, 1.0 = muy pulido)
uniform float matBrillo;      // Concentracion del reflejo (bajo = mancha amplia, alto = punto fino)
uniform float matAmbiental;   // Que tanta luz ambiental refleja (0.0 a 1.0)

uniform float matEmisivo;     // luz propia del material (0.0 = normal, 1.0 = autoiluminado)

out vec4 finalColor;

void main()
{
    vec3 N = normalize(fragNormal);
    vec3 V = normalize(viewPos - fragPosition);
    if (dosCaras == 1 && dot(N, V) < 0.0) N = -N;

    //Luz 1: global 
    vec3  L1   = normalize(-luzDir);
    float dif1 = max(dot(N, L1), 0.0);

    // Luz 2: spotlight 
    vec3  Ls   = spotPos - fragPosition;       // del pixel hacia el foco
    float dist = length(Ls);
    Ls = Ls / dist;
    float difS   = max(dot(N, Ls), 0.0);
    float cosAng = dot(-Ls, normalize(spotDir));
    float cono   = clamp((cosAng - spotExterior) / (spotInterior - spotExterior), 0.0, 1.0);
    float atenuacion = 1.0 / (1.0 + 0.02 * dist + 0.01 * dist * dist);

// Especular Blinn-Phong para luz global y spotlight
    vec3  H1    = normalize(L1 + V);
    float spec1 = (dif1 > 0.0) ? pow(max(dot(N, H1), 0.0), max(matBrillo, 1.0)) : 0.0;
    vec3  Hs    = normalize(Ls + V);
    float specS = (difS > 0.0) ? pow(max(dot(N, Hs), 0.0), max(matBrillo, 1.0)) : 0.0;
    vec4 base      = texture(texture0, fragTexCoord) * fragColor;
    vec3 difusa    = ambiente * matAmbiental + (luzColor * dif1 + spotColor * difS * cono * atenuacion) * matDifuso;
    vec3 especular = (luzColor * spec1 + spotColor * specS * cono * atenuacion) * matEspecular;
    
    vec3 emisivo = base.rgb * matEmisivo;   // conserva el azul propio del ojo aunque no haya luz
    finalColor   = vec4(base.rgb * difusa + especular + emisivo, base.a);
}