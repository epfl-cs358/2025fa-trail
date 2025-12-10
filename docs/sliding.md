---
title: Sliding Mechanism
layout: home
---


# How to Assemble the Sliding Mechanism

## 1. Materials
### Materials Required
- **6x** metal rods at least **17mm** long with a diameter of **3mm**
- **6x** [Bearing wheels](https://www.mcmaster.com/7487N17/)
- **4x or 6x** [M4 screws](https://www.mcmaster.com/92095A193/)
- **4x** [M3 screws](https://www.mcmaster.com/91292A112/)
- **4x** [M3 nuts](https://www.mcmaster.com/90205A342/)
- **2x** Stepper motors 28BYJ-48

### STL Models
- [2 Carts](https://github.com/epfl-cs358/2025fa-trail/blob/main/hardware/stl/carts.stl)
- [2 Motor wheels](https://github.com/epfl-cs358/2025fa-trail/blob/main/hardware/stl/motor%20wheels.stl)
- [6 Tires](https://github.com/epfl-cs358/2025fa-trail/blob/main/hardware/stl/tires.stl)

## 2. Printing
First, you will need to print the different pieces.

The **2 motor wheels** and **2 carts** (the two carts are different !!!) should be printed using PETG. While it is possible to print them together, it is preferable to use different colors.

The **6 tires** should be printed using TPU.

While the wheels and tires print relatively quickly, the carts will take more than 12 hours to print.

## 3. Drilling
All of these holes are designed to be 3mm wide. However, due to printing, the holes may be slightly smaller. It is advised to drill these holes to ensure the 3mm metal rods fit perfectly.

<img width="425" height="300" alt="Holes for rods" src="https://github.com/user-attachments/assets/7ad7673f-b8cb-48a7-955a-26b9e66a4586" />

_These holes could also be slightly enlarged to accommodate M4 inserts. But it is totally optional, and our build does not do it._

<img width="380" height="285" alt="Optional M4 insert holes" src="https://github.com/user-attachments/assets/9a186f19-ea0a-4f08-a639-7ae643264a5e" />

## 4. Assembly
#### Wheel Assembly
If printed correctly, the **6 bearing wheels** and **2 motor wheels** should fit perfectly inside the tires as shown below:

[Wheel and tire assembly](https://github.com/user-attachments/assets/671e9d8d-ddff-44fd-86d7-7cd766f1ed69)

_We recommend using glue to secure the wheels inside the tires._

You can also attach the motor wheel to the stepper motor:

[Motor wheel assembly](https://github.com/user-attachments/assets/3ad2a435-549d-4a01-89d5-daa51da167f9)

Once assembled, the wheels can be mounted on the cart as shown:

[Rod installation 1](https://github.com/user-attachments/assets/87dfae4c-0881-431f-89c3-7b6400822efb)

[Rod installation 2](https://github.com/user-attachments/assets/39c91e15-25f3-4021-8ee6-a4bbbe812dd4)

_The part of the rod that is sticking out can be cut down, as we did in our build._

No glue is needed for the rods to stick, as the rod barely fits inside the hole (You will have to apply significant pressure to insert the rods).

#### Motor Assembly
Using the M3 screws, M3 nuts, and Stepper motors, attach the stepper to the cart:

[Motor mounted on cart](https://github.com/user-attachments/assets/fd7af332-4842-4e07-91f4-8fcf53e1ab75)

Finally, use the remaining 4-6 M4 screws to attach the carts to the lifting platform. You will notice that only one side fits properly, **this is intentional**.
