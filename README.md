# Anomaly Logistics: Procedural Cargo & Physics Prototype (UE5)

Unreal Engine 5.8 (C++) technical prototype of a cargo delivery simulator in an anomalous zone, built on **Chaos Physics**.

The project focuses on physically accurate payload securing, dynamic vehicle center-of-mass shifting, and modular environmental hazards.

---

## 1. Procedural Cargo Strap System (`UVehicleCargoStrapComponent`)

**Source Code:** [VehicleCargoStrapComponent.h](Source/MyGame/VehicleCargoStrapComponent.h) | [VehicleCargoStrapComponent.cpp](Source/MyGame/VehicleCargoStrapComponent.cpp)

<table>
  <tr>
    <td width="55%" valign="top">
      <h3>• Dynamic 2D Convex Hull &amp; Spatial Sleep</h3>
      <ul>
        <li><b>Adaptive Contour Generation:</b> Scans payload geometry between vehicle hooks to compute a convex hull, wrapping tightly around crates, barrels, and multi-layered cargo stacks.</li>
        <li><b>Zero-Allocation Tick &amp; Lazy Rescan:</b> Binds bend nodes to cargo local space (<code>LocalPos</code>) and suspends raycasts and mesh updates while cargo remains stationary, scaling to 30–40+ active straps without heap allocations.</li>
      </ul>
    </td>
    <td width="45%" align="center">
      <img src="GameGIFs/StrapConvexHull.gif" width="100%" alt="Dynamic Strap Contour"/>
    </td>
  </tr>
  <tr>
    <td width="55%" valign="top">
      <h3>• Node Tension, Coulomb Friction &amp; Snapping</h3>
      <ul>
        <li><b>Stability-Capped Hooke's Law:</b> Computes tension from strap elongation (<code>Stretch</code>) with frequency clamping (<code>MaxOmegaDt</code>) to prevent numerical instability across both lightweight boxes and heavy barrels.</li>
        <li><b>Static Friction &amp; Overload Break:</b> Applies Coulomb dry friction (<code>Mu</code>) to prevent lateral sliding in turns and triggers dynamic snapping (<code>OnStrapSnapped</code>) if overload persists beyond <code>OverloadGraceTime</code>.</li>
      </ul>
    </td>
    <td width="45%" align="center">
      <img src="GameGIFs/StrapForceAndBreak.gif" width="100%" alt="Node Force and Friction"/>
    </td>
  </tr>
</table>

---

## 2. Dynamic Vehicle Mass &amp; Center-of-Mass Shift (`APlayerVehicle`)

**Source Code:** [PlayerVehicle.h](Source/MyGame/PlayerVehicle.h) | [PlayerVehicle.cpp](Source/MyGame/PlayerVehicle.cpp)

<table>
  <tr>
    <td width="55%" valign="top">
      <h3>• Real-Time Payload Inertia Integration</h3>
      <ul>
        <li><b>Weighted Center of Mass:</b> Queries all strapped cargo components each tick via <code>GetAllHeldCargo()</code> without collision sweeps and dynamically shifts <code>CenterOfMassOverride</code> on <code>UChaosWheeledVehicleMovementComponent</code>.</li>
        <li><b>Authentic Handling Impact:</b> High roof-mounted loads raise the vehicle's center of gravity, increasing body roll in corners and pitch during braking without artificial downward suspension compression.</li>
      </ul>
    </td>
    <td width="45%" align="center">
      <img src="GameGIFs/VehicleCenterOfMass.gif" width="100%" alt="Dynamic Center of Mass"/>
    </td>
  </tr>
</table>

---

## 3. Interactive Cargo Handling &amp; Hook Lashing (`APlayer_Character`)

**Source Code:** [Player_Character.h](Source/MyGame/Player_Character.h) | [Player_Character.cpp](Source/MyGame/Player_Character.cpp) | [VehicleStrapInterface.h](Source/MyGame/VehicleStrapInterface.h)

<table>
  <tr>
    <td width="55%" valign="top">
      <h3>• Physics Grabbing &amp; Interface-Driven Lashing</h3>
      <ul>
        <li><b>Physical Cargo Manipulation:</b> Uses <code>UPhysicsHandleComponent</code> with selective collision filtering to pick up, rotate, and stack physical payloads up to 100 kg onto the vehicle.</li>
        <li><b>Decoupled Hook System:</b> Connects two vehicle anchor points (<code>SocketHook</code>) via <code>IVehicleStrapInterface</code>, decoupling player logic from specific vehicle or trailer classes.</li>
      </ul>
    </td>
    <td width="45%" align="center">
      <img src="GameGIFs/CargoLoadingAndLashing.gif" width="100%" alt="Cargo Loading and Lashing"/>
    </td>
  </tr>
</table>

---

## 4. Modular Anomaly System (`AAnomaly_Base`, `AGravity_Zone` &amp; `AEMP_Zone`)

**Source Code:** [Anomaly_Base.h](Source/MyGame/Anomaly_Base.h) | [Anomaly_Base.cpp](Source/MyGame/Anomaly_Base.cpp) | [Gravity_Zone.h](Source/MyGame/Gravity_Zone.h) | [Gravity_Zone.cpp](Source/MyGame/Gravity_Zone.cpp) | [EMP_Zone.h](Source/MyGame/EMP_Zone.h) | [EMP_Zone.cpp](Source/MyGame/EMP_Zone.cpp) | [EMP_Affectable.h](Source/MyGame/EMP_Affectable.h)

<table>
  <tr>
    <td width="55%" valign="top">
      <h3>• Gravitational Vortex (<code>AGravity_Zone</code>)</h3>
      <ul>
        <li><b>Event-Driven Dormancy (<code>AAnomaly_Base</code>):</b> Inherits from an abstract trigger base that keeps <code>Tick</code> disabled until a player or vehicle enters the hazard zone.</li>
        <li><b>Inverse-Square Singularity &amp; Discharge:</b> Caches overlapping physics bodies with <i>O(1)</i> swaps and pulls them toward the core along a quadratic acceleration curve (<i>1/r&sup2;</i>), stressing cargo straps before unleashing a timed radial discharge impulse (<code>TriggerDischarge</code>).</li>
      </ul>
    </td>
    <td width="45%" align="center">
      <img src="GameGIFs/GravityAnomaly.gif" width="100%" alt="Gravitational Vortex Anomaly"/>
    </td>
  </tr>
  <tr>
    <td width="55%" valign="top">
      <h3>• Electromagnetic Storm Zone (<code>AEMP_Zone</code>)</h3>
      <ul>
        <li><b>Interface-Driven Disruption (<code>IEMP_Affectable</code>):</b> Decouples anomaly logic from specific vehicle or gadget classes using a lightweight C++ interface.</li>
        <li><b>Engine Stall &amp; Momentum Gameplay:</b> Cuts vehicle throttle and shifts transmission to neutral while inside the electromagnetic field, forcing players to rely on conserved momentum to coast out of the zone.</li>
      </ul>
    </td>
    <td width="45%" align="center">
      <img src="GameGIFs/EMPZone.gif" width="100%" alt="EMP Zone Anomaly"/>
    </td>
  </tr>
</table>
---

## Tech Stack
* **Engine:** Unreal Engine 5.8
* **Language:** C++ (Chaos Wheeled Vehicle, `UPhysicsHandleComponent`, `UCableComponent`, `URadialForceComponent`, `TG_PostPhysics` synchronization)
