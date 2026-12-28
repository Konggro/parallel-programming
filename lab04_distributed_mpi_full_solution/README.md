# F.CSM306 Лаборатори ажил №4

Энэ project нь Lab-04-ийн бүх шаардлагыг 2 хэсгээр хэрэгжүүлсэн.

---

## I хэсэг: Distributed Socket.IO system

### Шаардлагууд

- Server A `8001` порт дээр ажиллана.
- Server B `8002` порт дээр ажиллана.
- Клиентүүд Socket.IO ашиглан сервертэй холбогдоно.
- Server A болон Server B хооронд message дамжуулна.
- Load balancing:
  - Тэгш дугаартай client -> Server A
  - Сондгой дугаартай client -> Server B
- Fault tolerance:
  - Server A унтарвал шинэ client хүсэлтүүд Server B рүү шилжинэ.
  - Server B дээр байгаа клиентүүд хоорондоо үргэлжлүүлэн message солилцоно.

### Ажиллуулах

```bash
npm install
```

Terminal 1:

```bash
node serverA.js
```

Terminal 2:

```bash
node serverB.js
```

Terminal 3:

```bash
node client.js 1
```

Terminal 4:

```bash
node client.js 2
```

Terminal 5:

```bash
node client.js 3
```

Message бичээд Enter дарна.

### Fault tolerance шалгах

1. Server A-г ажиллуулж байгаа terminal дээр `Ctrl + C` дарж унтраана.
2. Шинэ client ажиллуулна:

```bash
node client.js 4
```

3. Client 4 анх Server A рүү орох ёстой боловч A унтарсан тул Server B рүү шилжинэ.

---

## II хэсэг: MPI 1D Heat Diffusion

### Шаардлагууд

- Нийт цэгийн тоо: `N = 4096`
- Process count: `4`
- Process бүрийн local цэг: `1024`
- Эхлэх дулаан: Rank 0-ийн зүүн талд `100.0`
- Бусад бүх температур: `0.0`
- Алхамууд: `100`, `1000`
- Дулаан дамжуулалтын коэффициент: `C = 0.25`
- Formula:

```text
next_temp[i] = current_temp[i] + C * (current_temp[i - 1] - 2.0 * current_temp[i] + current_temp[i + 1])
```

### Compile

Linux/macOS дээр MPI суусан байх хэрэгтэй.

```bash
mpic++ heat_mpi.cpp -o heat_mpi -std=c++20
```

### 100 алхам ажиллуулах

```bash
mpirun -n 4 ./heat_mpi 100
```

Үүсэх файл:

```text
output_100.csv
```

### 1000 алхам ажиллуулах

```bash
mpirun -n 4 ./heat_mpi 1000
```

Үүсэх файл:

```text
output_1000.csv
```

### Graph зурах

```bash
python3 plot_heat.py output_100.csv
```

эсвэл

```bash
python3 plot_heat.py output_1000.csv
```

---

## Багшид тайлбарлах товч ойлголт

### I хэсэг

Энэ хэсэгт хоёр сервертэй distributed system хийсэн. Client бүр шууд нэг серверт холбогддог боловч серверүүд хоорондоо message солилцдог. Тиймээс Server A дээр ирсэн message Server B дээрх client-д хүрнэ. Client-үүдийг тэгш, сондгой ID-аар ялгаж load balancing хийсэн. Server A унтарвал шинэ client Server B рүү автоматаар шилжиж, үйлчилгээ бүрэн тасалдахгүй ажиллана.

### II хэсэг

Энэ хэсэгт 1D савааны дулааны тархалтыг MPI ашиглан бодсон. Нийт 4096 цэгийг 4 процессод хуваасан. Process бүр өөрийн хэсгийн температурыг бодох боловч захын цэгүүдийг бодохын тулд хөрш process-оос boundary утга солилцоно. Эцэст нь бүх process-ийн үр дүнг Rank 0 дээр цуглуулж CSV файл үүсгээд graph зурна.
