#ifndef CHURCH_FLOORPLAN_H
#define CHURCH_FLOORPLAN_H

#include <vector>
#include <glm/glm.hpp>
#include <algorithm>

// Dimensões do desenho (assumindo que cada quadrado na grade é uma unidade)
// Largura total: 10 unidades
// Altura total: 12 unidades (até o ponto mais alto)
const float CHURCH_WIDTH = 10.0f;
const float CHURCH_HEIGHT = 12.0f;

// Pontos de controle para a simetria
const float chamfer_size = 1.0f; // Tamanho do chanfro nas esquinas superiores
const float arc_radius = 5.0f;   // Raio do arco do topo

// A forma será desenhada no plano XZ
// Y será a coordenada de altura, que será zero para o chão

// Esta função gera os vértices para o contorno do polígono.
// Ela usa GL_LINE_LOOP para desenhar o contorno.
std::vector<glm::vec3> createChurchOutline() {
    std::vector<glm::vec3> vertices;

    // Coordenadas dos vértices
    // Note que Y é sempre 0 para desenhar no plano do "chão"
    
    // Pontos do lado esquerdo (começando pela base)
    vertices.push_back(glm::vec3(-CHURCH_WIDTH / 2.0f, 0.0f, 0.0f));
    vertices.push_back(glm::vec3(-CHURCH_WIDTH / 2.0f, 0.0f, 9.0f));
    
    // Chanfro superior esquerdo
    vertices.push_back(glm::vec3(-CHURCH_WIDTH / 2.0f + chamfer_size, 0.0f, 10.0f));
    
    // Ponto mais alto do arco
    vertices.push_back(glm::vec3(0.0f, 0.0f, CHURCH_HEIGHT));
    
    // Chanfro superior direito
    vertices.push_back(glm::vec3(CHURCH_WIDTH / 2.0f - chamfer_size, 0.0f, 10.0f));
    
    // Pontos do lado direito
    vertices.push_back(glm::vec3(CHURCH_WIDTH / 2.0f, 0.0f, 9.0f));
    vertices.push_back(glm::vec3(CHURCH_WIDTH / 2.0f, 0.0f, 0.0f));
    
    // Base inferior (fechando o loop)
    vertices.push_back(glm::vec3(-CHURCH_WIDTH / 2.0f, 0.0f, 0.0f));

    return vertices;
}


// Esta função gera os vértices para preencher o polígono.
// Ela cria triângulos usando um ponto central para preencher a forma.
std::vector<glm::vec3> createChurchFloor() {
    std::vector<glm::vec3> vertices;
    
    // Ponto central para triangulação (no meio da base)
    glm::vec3 center = glm::vec3(0.0f, 0.0f, CHURCH_HEIGHT / 2.0f);

    // Vértices do contorno
    std::vector<glm::vec3> outline = createChurchOutline();

    // Cria os triângulos a partir do centro
    for (size_t i = 0; i < outline.size() - 1; ++i) {
        vertices.push_back(center);
        vertices.push_back(outline[i]);
        vertices.push_back(outline[i+1]);
    }
    
    // Fecha o último triângulo
    vertices.push_back(center);
    vertices.push_back(outline.back());
    vertices.push_back(outline.front());

    return vertices;
}

std::vector<glm::vec3> createChurchWalls(float wallHeight) {
    std::vector<glm::vec3> vertices;
    std::vector<glm::vec3> outline = createChurchOutline();
    for (size_t i = 0; i < outline.size()-1; ++i) {
        glm::vec3 A = outline[i];
        glm::vec3 B = outline[i+1];
        glm::vec3 A_top = glm::vec3(A.x, wallHeight, A.z);
        glm::vec3 B_top = glm::vec3(B.x, wallHeight, B.z);

        // Triângulo 1
        vertices.push_back(A);
        vertices.push_back(B);
        vertices.push_back(B_top);
        // Triângulo 2
        vertices.push_back(A);
        vertices.push_back(B_top);
        vertices.push_back(A_top);
    }
    return vertices;
}

// Gera vértices para as paredes, deixando um vão de porta na face frontal (Z==0)
std::vector<glm::vec3> createChurchWallsWithDoor(float wallHeight, float doorWidth, float doorHeight, float doorCenterX = 0.0f) {
    std::vector<glm::vec3> vertices;
    std::vector<glm::vec3> outline = createChurchOutline();

    // limites do vão da porta em X
    float doorLeftX  = doorCenterX - doorWidth * 0.5f;
    float doorRightX = doorCenterX + doorWidth * 0.5f;

    for (size_t i = 0; i < outline.size() - 1; ++i) {
        glm::vec3 A = outline[i];
        glm::vec3 B = outline[i+1];

        // normaliza A.x <= B.x para facilitar (apenas para arestas horizontais)
        if (A.z == 0.0f && B.z == 0.0f) {
            // esta é a face frontal reta (base). Vamos criar 0..doorLeft e doorRight..end
            float leftX = std::min(A.x, B.x);
            float rightX = std::max(A.x, B.x);

            // segmento esquerdo (se houver espaço)
            if (doorLeftX > leftX + 0.0001f) {
                glm::vec3 L1 = glm::vec3(leftX, 0.0f, 0.0f);
                glm::vec3 L2 = glm::vec3(std::min(doorLeftX, rightX), 0.0f, 0.0f);
                glm::vec3 L1_top = glm::vec3(L1.x, wallHeight, L1.z);
                glm::vec3 L2_top = glm::vec3(L2.x, wallHeight, L2.z);

                // dois triângulos formando o retângulo vertical
                vertices.push_back(L1);      vertices.push_back(L2);      vertices.push_back(L2_top);
                vertices.push_back(L1);      vertices.push_back(L2_top);   vertices.push_back(L1_top);
            }

            // segmento direito (se houver espaço)
            if (doorRightX < rightX - 0.0001f) {
                glm::vec3 R1 = glm::vec3(std::max(doorRightX, leftX), 0.0f, 0.0f);
                glm::vec3 R2 = glm::vec3(rightX, 0.0f, 0.0f);
                glm::vec3 R1_top = glm::vec3(R1.x, wallHeight, R1.z);
                glm::vec3 R2_top = glm::vec3(R2.x, wallHeight, R2.z);

                vertices.push_back(R1);      vertices.push_back(R2);      vertices.push_back(R2_top);
                vertices.push_back(R1);      vertices.push_back(R2_top);   vertices.push_back(R1_top);
            }

            // opcional: bordas verticais do vão (pequeno lint) — podem ser desenhadas como pilares
            // cria pilares até doorHeight (se doorHeight < wallHeight)
            if (doorHeight < wallHeight - 0.0001f) {
                // pilar esquerdo
                if (doorLeftX > leftX + 0.0001f && doorLeftX < rightX - 0.0001f) {
                    glm::vec3 PLb = glm::vec3(doorLeftX, 0.0f, 0.0f);
                    glm::vec3 PLt = glm::vec3(doorLeftX, doorHeight, 0.0f);
                    glm::vec3 PLb_out = glm::vec3(doorLeftX, 0.0f, 0.0f); // mesma face, apenas vertical line as thin quad not implemented
                    // se quiser, pode construir um pequeno quadro / pilar com espessura
                }
                // pilar direito (idem)
            }
        } else {
            // aresta qualquer (não frontal) — desenha parede completa entre A e B
            glm::vec3 A_top = glm::vec3(A.x, wallHeight, A.z);
            glm::vec3 B_top = glm::vec3(B.x, wallHeight, B.z);

            // Triângulo 1
            vertices.push_back(A);
            vertices.push_back(B);
            vertices.push_back(B_top);
            // Triângulo 2
            vertices.push_back(A);
            vertices.push_back(B_top);
            vertices.push_back(A_top);
        }
    }

    return vertices;
}

// Esta função cria um telhado em forma de um polígono plano que cobre o topo das paredes.
// Ele pega o contorno do chão, eleva os vértices e os triangula para formar uma superfície.
std::vector<glm::vec3> createChurchRoof(float wallHeight) {
    std::vector<glm::vec3> vertices;
    std::vector<glm::vec3> outline = createChurchOutline();

    // A nova geometria será criada elevando os pontos do contorno do chão
    std::vector<glm::vec3> roofOutline;
    for (const auto& v : outline) {
        roofOutline.push_back(glm::vec3(v.x, wallHeight, v.z));
    }

    // Agora, triangulamos essa nova forma para criar o telhado sólido.
    // Usamos um ponto central para conectar todos os vértices.
    glm::vec3 center = glm::vec3(0.0f, wallHeight, CHURCH_HEIGHT / 2.0f);

    for (size_t i = 0; i < roofOutline.size() - 1; ++i) {
        vertices.push_back(center);
        vertices.push_back(roofOutline[i]);
        vertices.push_back(roofOutline[i+1]);
    }
    
    // Fecha o último triângulo
    vertices.push_back(center);
    vertices.push_back(roofOutline.back());
    vertices.push_back(roofOutline.front());

    return vertices;
}

#endif