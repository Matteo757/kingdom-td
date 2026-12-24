#ifndef KTD_OBJMODEL_H
#define KTD_OBJMODEL_H

#include <array>
#include <stdexcept>
#include <string>
#include <vector>

namespace ktd {

// Eén hoekpunt zoals de grafische kaart het krijgt: negen floats na elkaar in het geheugen.
struct ModelVertex {
    std::array<float, 3> position;
    std::array<float, 3> normal;   // de richting waarin het vlak kijkt, nodig voor het licht
    std::array<float, 3> color;
};

// Het modelbestand is ongeldig of bevat geen enkel vlak.
class ModelError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Zet een OBJ-bestand om naar driehoeken: elke drie opeenvolgende hoekpunten vormen één driehoek. De kleuren komen uit het
// bijhorende MTL-bestand (Kd); een onbekend materiaal wordt grijs. Het model wordt rechtop gezet (de langste kant wordt de
// hoogte), in het midden geplaatst en 2 eenheden hoog gemaakt, dus elk model past in beeld, hoe groot het bestand ook is.
// Gooit ModelError bij een ongeldig bestand.
std::vector<ModelVertex> parseObj(const std::string& objText, const std::string& mtlText = "");

}

#endif  // KTD_OBJMODEL_H
