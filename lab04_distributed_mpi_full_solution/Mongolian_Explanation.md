# Lab-04 тайлбар

## I хэсэг: Distributed Socket.IO систем

Энэ хэсэгт бид хоёр сервертэй систем хийсэн.

- Server A: 8001 порт
- Server B: 8002 порт

Клиентүүд Socket.IO ашиглан серверт холбогдоно.

Даалгаврын гол санаа нь нэг сервер дээр ирсэн message зөвхөн тэр серверийн client-д биш, нөгөө серверийн client-д бас очих ёстой.

Жишээ нь:

```text
Client 2 -> Server A -> Server B -> Client 1
```

гэсэн замаар message дамжина.

## Load balancing

Client ID-аар аль серверт холбогдохыг шийдсэн.

```text
Тэгш ID -> Server A
Сондгой ID -> Server B
```

Жишээ:

```text
Client 1 -> Server B
Client 2 -> Server A
Client 3 -> Server B
Client 4 -> Server A
```

Ингэснээр ачааллыг хоёр серверт ойролцоогоор тэнцүү хувааж байна.

## Fault tolerance

Server A унтарсан үед шинэ client A рүү орох гэж оролдоод чадалгүй Server B рүү шилжинэ.

Мөн Server B дээр байгаа client-үүд өөр хоорондоо message дамжуулсаар байна.

Энэ нь системийн нэг хэсэг доголдсон ч үйлчилгээ бүрэн зогсохгүй гэсэн санаа юм.

---

## II хэсэг: MPI Heat Diffusion

Энэ хэсэгт урт төмөр савааны дулаан хэрхэн тархахыг бодсон.

Савааг 4096 ширхэг жижиг цэгтэй 1D массив гэж үзсэн.

```text
N = 4096
process size = 4
local_n = 4096 / 4 = 1024
```

Process бүр 1024 цэг хариуцна.

## Boundary exchange

Process бүр өөрийн доторх цэгүүдийг бодож чадна. Гэхдээ захын цэгийг бодоход хөрш process-ийн утга хэрэгтэй.

Тиймээс process бүр:

- зүүн захын утгаа зүүн хөрш рүү явуулна
- баруун захын утгаа баруун хөрш рүү явуулна
- хөршөөсөө boundary утга авна

## Formula

Дулааны шинэ утгыг дараах finite difference formula-аар бодсон.

```text
next_temp[i] = current_temp[i] + C * (current_temp[i - 1] - 2.0 * current_temp[i] + current_temp[i + 1])
```

Энд:

- `current_temp[i]` = одоогийн температур
- `next_temp[i]` = дараагийн алхмын температур
- `C = 0.25` = дулаан дамжуулалтын коэффициент

## Үр дүн

Бүх process өөрийн хэсгээ бодож дууссаны дараа Rank 0 дээр бүх өгөгдлийг цуглуулна.

Rank 0 дараах CSV файлыг үүсгэнэ.

```text
position,temperature
0,100.0
1,99.8
...
4095,0.0
```

Дараа нь Python ашиглан graph зурна.

X тэнхлэг нь position, Y тэнхлэг нь temperature байна.
