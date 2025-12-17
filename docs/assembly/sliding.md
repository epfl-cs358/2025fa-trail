---
title: Sliding Mechanism
layout: default
parent: Hardware
nav_order: 2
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

<img  width="854" height="480" alt="Holes for rods" src="/2025fa-trail/assets/sliding/Holes for rods.png" />

_These holes could also be slightly enlarged to accommodate M4 inserts. But it is totally optional, and our build does not do it._

<img  width="854" height="480" alt="Optional M4 insert holes" src="/2025fa-trail/assets/sliding/Optional M4 insert holes.png" />

## 4. Assembly
### Wheel Assembly
If printed correctly, the **6 bearing wheels** and **2 motor wheels** should fit perfectly inside the tires as shown below:

<video width="854" height="480" controls>
  <source src="/2025fa-trail/assets/sliding/Wheel%20and%20tire%20assembly.mp4" type="video/mp4">
</video>

_We recommend using glue to secure the wheels inside the tires._

You can also attach the motor wheel to the stepper motor:
<video width="854" height="480" controls>
  <source src="/2025fa-trail/assets/sliding/Motor wheel assembly.mp4" type="video/mp4">
</video>

Once assembled, the wheels can be mounted on the cart as shown:

<video width="854" height="480" controls>
  <source src="/2025fa-trail/assets/sliding/Rod installation 1.mp4" type="video/mp4">
</video>

<video width="854" height="480" controls>
  <source src="/2025fa-trail/assets/sliding/Rod installation 2.mp4" type="video/mp4">
</video>

_The part of the rod that is sticking out can be cut down, as we did in our build._

No glue is needed for the rods to stick, as the rod barely fits inside the hole (You will have to apply significant pressure to insert the rods).

### Motor Assembly
Using the M3 screws, M3 nuts, and Stepper motors, attach the stepper to the cart:

<video width="854" height="480" controls>
/assets/sliding/Motor%20mounted%20on%20cart.mp4
  <source src="/2025fa-trail/assets/sliding/Motor mounted on cart.mp4" type="video/mp4">
</video>

Finally, use the remaining 4-6 M4 screws to attach the carts to the lifting platform. You will notice that only one side fits properly, **this is intentional**.

### Rails

Holes have to be drilled into the bars to put screws and not disturb the wheels when passing over
<img  width="302" height="403" alt="Rails" src="/2025fa-trail/assets/sliding/Rails.jpg" />
<img  width="302" height="403" alt="Rails" src="/2025fa-trail/assets/sliding/Rails2.jpg" />