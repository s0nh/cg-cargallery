# CarGallery

> 컴퓨터그래픽스 기말프로젝트 · Interactive 3D Virtual Exhibition

가상 공간에서 열리는 **모빌리티쇼**입니다. 사용자는 원형 전시장을 1인칭으로 걸어 다니며 전시대 위의 차량 5대를 둘러보고, 마음에 드는 차를 골라 **직접 커스터마이징**할 수 있습니다. 차체 색과 도장 재질을 바꾸고, 차체에 붓으로 그림을 그리고, 운전석에 타 볼 수 있습니다. OpenGL 3.3 Core Profile과 GLSL로 구현했습니다.

## 실행 방법

- 컴파일: `CarGallery/*.cpp`, `external/src/glad.c`, `external/imgui/*.cpp`
- include 경로: `external/include`, `external/imgui` / 링크: GLFW
- **작업 디렉터리는 `CarGallery/`** 입니다(셰이더와 `assets/`를 상대 경로로 읽습니다).

```bash
# Linux 예시
g++ -std=c++17 -O2 -ICarGallery -Iexternal/include -Iexternal/imgui \
    CarGallery/*.cpp external/src/glad.c external/imgui/*.cpp -lglfw -ldl -o cargallery
cd CarGallery && ../cargallery
```

Visual Studio에서는 위 파일과 경로를 프로젝트에 설정하고 작업 디렉터리를 `CarGallery/`로 지정합니다. 차 모델이 커서 시작할 때 로딩에 수십 초가 걸리므로 Release 빌드를 권장합니다.

## 조작법

| 입력 | 동작 |
| --- | --- |
| `W` `A` `S` `D` | 이동 (`Shift`: 빠르게) |
| 마우스 | 시점 회전 |
| `Tab` | 마우스 커서 표시/숨김 (ImGui 창 조작) |
| 왼쪽 클릭 | 차 선택 (화면 가운데 점 / `Tab` 모드에서는 커서 위치) |
| 왼쪽 드래그 | `Paint mode`에서 차체에 칠하기 (`Eraser`: 지우기) |
| `E` | 가까운 차에 타기 / 내리기 (운전석 시점) |
| `Esc` | 종료 |

- **Customize 창**: 차 선택, 차체 색, 도장 프리셋(Gloss / Matte / Metal / Chrome)과 Metallic·Roughness, Privacy glass
- **Pick & Paint 창**: 클릭 정보와 BVH / 전수 검사 시간, 페인트 설정(색, 붓 크기, 지우기)

## 구현한 기능

- **전시장**: 원형 홀과 전시 공간 5곳, 대리석 바닥, 벽·전시대 충돌
- **조명과 그림자**: 천장 점광원 + 전시 공간마다 스포트라이트, 스포트라이트별 shadow map
- **Environment mapping**: 차마다 자기 위치에서 구운 큐브맵으로 차체에 주변 반사. 거칠수록 흐린 밉 레벨을 읽음
- **PBR**: Cook-Torrance BRDF(GGX · Smith · Fresnel-Schlick) metallic-roughness 재질, 파트(도장·유리·금속·타이어 등)별 재질 자동 지정
- **유리**: 보는 각도에 따라 투명도가 변하는 반투명 유리, 프라이버시 유리, 램프 커버 분리
- **BVH 피킹**: 클릭 광선을 차별 BVH로 교차시켜 차·파트 선택
- **Vertex painting**: 붓이 닿는 꼭짓점을 BVH 구 검사로 찾아 꼭짓점 색으로 칠함. 차 모델의 UV가 겹치거나 없어서 텍스처 대신 꼭짓점에 저장
- **Mesh subdivision**: 붓 자국이 세밀하도록 도장 메시를 모든 변이 2 cm 이하가 될 때까지 가장 긴 변의 중점에서 분할
- **운전석 탑승**: `E`로 가까운 차에 타서 운전석 시점으로 보기

## 실험 결과

Ryzen 5 5600X, `-O2` 빌드, CPU 단일 스레드에서 프로젝트 코드로 측정했습니다. 꼭짓점 수는 삼각형 수 × 3입니다.

### 1. Mesh subdivision에 따른 꼭짓점 증가량

| 차 | 도장 꼭짓점 (분할 전 → 후) | 차 전체 꼭짓점 (분할 전 → 후) |
| --- | --- | --- |
| Lamborghini Countach | 76,044 → 993,027 (×13.1) | 848,547 → 1,765,530 (×2.08) |
| Tesla Roadster | 462,726 → 1,302,708 (×2.8) | 1,826,550 → 2,666,532 (×1.46) |
| Mercedes-Benz S65 | 126,543 → 1,412,181 (×11.2) | 1,676,784 → 2,962,422 (×1.77) |
| Jeep Gladiator | 108,339 → 1,964,106 (×18.1) | 904,431 → 2,760,198 (×3.05) |
| Kia Optima K5 | 43,713 → 1,072,974 (×24.5) | 726,213 → 1,755,474 (×2.42) |

### 2. 붓 1번에 거리를 계산하는 꼭짓점 수 (BVH 적용)

붓 반지름 8 cm, 도장 위 무작위 위치 200곳의 평균입니다. 전수 검사는 모든 꼭짓점의 거리를 계산하고, BVH는 구와 겹치는 리프의 삼각형 꼭짓점만 계산합니다. 두 방법이 찾은 꼭짓점은 200곳 모두 같았습니다.

| 차 | 전수 검사 | BVH | 실제 구 안 꼭짓점 | 감소 |
| --- | --- | --- | --- | --- |
| Countach | 1,765,530 | 3,114 | 2,314 | 1/567 |
| Roadster | 2,666,532 | 7,086 | 5,958 | 1/376 |
| S65 | 2,962,422 | 4,434 | 3,330 | 1/668 |
| Gladiator | 2,760,198 | 5,075 | 3,886 | 1/544 |
| Optima | 1,755,474 | 2,994 | 2,293 | 1/586 |

### 3. 붓 1번의 latency (CPU 단일 스레드)

실험 2와 같은 조건에서 구 안의 꼭짓점 목록을 구하는 시간입니다(거리 계산 포함, 워밍업 후 7회 반복의 중앙값).

| 차 | 전수 검사 | BVH | Speedup |
| --- | --- | --- | --- |
| Countach | 1.97 ms | 0.041 ms | ×48.0 |
| Roadster | 3.17 ms | 0.078 ms | ×40.7 |
| S65 | 3.57 ms | 0.056 ms | ×63.4 |
| Gladiator | 3.29 ms | 0.070 ms | ×47.1 |
| Optima | 1.95 ms | 0.036 ms | ×53.9 |

## 팀 구성 및 기여

| 담당 | 기여 |
| --- | --- |
| 왕민 | 카메라 이동, 전시장 모델링과 충돌, 조명, shadow map, environment mapping, BVH 구축과 광선 피킹 |
| 손혜성 | 차량 에셋 선정과 변환, 차량 배치, 커스터마이징 UI, PBR 재질, 유리, 운전석 탑승, vertex painting, mesh subdivision, 성능 실험 |

## 기술 스택

C++17, OpenGL 3.3 Core Profile (GLSL), GLFW, GLAD, GLM, Dear ImGui

## 외부 에셋 출처

| 에셋 | 출처 | 라이선스 |
| --- | --- | --- |
| Lamborghini Countach LPI 800-4 2022 (`countach.obj`) | ["2022 Lamborghini Countach LPI 800-4"](https://sketchfab.com/3d-models/2022-lamborghini-countach-lpi-800-4-49eade6528b942e4aea561c408072939) by Ddiaz Design | CC BY 4.0 |
| Tesla Roadster 2020 (`roadster.obj`) | ["Tesla Roadster 2020"](https://sketchfab.com/3d-models/tesla-roadster-2020-1fbf29e297bd4a17ac39a00a378441d8) by metarex.4d | CC BY 4.0 |
| Mercedes-Benz S65 W222 (`s65.obj`) | ["Mersedes-Benz s65 w222"](https://sketchfab.com/3d-models/mersedes-benz-s65-w222-f42d9d13b0404b5b9a2302a4c590a94d) by Black Snow | CC BY 4.0 |
| Jeep Gladiator 2020 (`gladiator.obj`) | ["2020 Jeep Gladiator"](https://sketchfab.com/3d-models/2020-jeep-gladiator-98bc399af1e948eda5db6d75c5bb649d) by Ddiaz Design | CC BY-NC-SA 4.0 |
| Kia Optima K5 (`optima.obj`) | ["Kia optima k5"](https://sketchfab.com/3d-models/kia-optima-k5-6fc788c08348419d92588f2f541c5b50) by dannzjs | CC BY 4.0 |

차량은 Sketchfab glTF를 `tools/gltf2obj.py`로 OBJ로 바꾼 것입니다. 모양과 재질 이름만 남기고 색·텍스처는 버렸으며, 외관은 코드에서 정합니다. 원본 라이선스 문구는 `CarGallery/assets/cars/*_license.txt`에 있습니다.
