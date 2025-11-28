# Roboter-Wächter

## Projektbeschreibung

- Zwei Roboter
- Roboter stehen an bekannten Stellen auf dem Flur
- Ein Roboter startet woanders und fährt in die Nähe des anderen Roboters
- Dann sagt er dem  wartenden Roboter ein Codewort aus einer Liste
- Falls es richtig ist, darf der ankommende Roboter ins Lager (Zielposition 1)
- Falls es falsch ist, schlägt der wartende Roboter Alarm und fährt zur Polizei (Zielposition 3)

## Projekt nutzen

Um den Worspace mit den packages nutzen zu könnnen, befolgen Sie die folgenden Schritte
1. Den Worspace herunterladen
2. Im Root-Verzeichnis sein

```bash
cd ~/ros2_wachroboter 
```
3. Das Projekt bauen

```bash
# Alle packages bauen
colcon build
```

4. Ablauf

![Ablauf](./assets/Ablauf_Robotik.drawio.png)

```bash
ros2 run ros2_controller controller_node --ros-args -p guest_node:=29 -p guard_node:=31
ros2 launch wachrobots launch1.py
ros2 launch wachrobots launch2.py
```

## Aufgaben

### Karte erstellen

- Wie in Aufgabe 5 eine Karte in Rviz erstellen
- Diese Karte dann mit dem Befehl `ros2 run nav2_map_server map_saver_cli -f <map_name>` speichern

### Kommunikation programmieren

- Publisher, Subscriber und einem Controller
- Pub und Sub laufen auf dem jeweiligen Rosbot (bzw. in deren ROS_DOMAIN_IDs)
- Controller läuft auf einem Rechner

- Controller subscribed Topic von dem Publisher für die erste Zielpose (goalPose1)
- Kommunikation beginnt nachdem der startende Roboter sein erstes Ziel (bereits durch die launch1.py file mitgegeben) erreicht

- Kommunikationsablauf:
	- **Pub (Robot A)**: veröffentlicht auf `auth/codeword`
	- **Controller**: Kann in ROS_DOMAIN_ID=a und =b sein und abonniert `auth/codeword` in DOMAIN_ID=a
	- **Controller**: veröffentlicht die Empfangenen Nachrichten auf `auth/codeword` in DOMAIN_ID=b
	- **Sub (Robot B)**: kann `auth/codeword`durch den Controller abonnieren
	- **Pub (Robot B)**: veröffentlicht Antwort auf `auth/result`
	- **Controller**: Kann in ROS_DOMAIN_ID=a und =b sein und abonniert `auth/result` in DOMAIN_ID=b
	- **Controller**: schickt basierend auf dem Ergebnis entweder in ID=a oder =b die neue Zielpose

### Karten-basiert anhand der Antwort zu Ziel 1 oder Ziel 2 fahren

- mit `ros2 navigation Stack`, der erstellen Karte und einer überarbeiteten Params-File (inkl. Initialpose)
- der Controller sendet dann das neue Ziel an einen der Roboter nach deren Kommunikation (basierend auf dem Ergebnis der Kommunikation)


### Aufgabenverteilung (Kernbereiche)
(alle haben bei allem mal mitgeholfen)

```bash
Pascal: nav2, config, launch, CMakeLists, Debugging                   -->  Karten-basiert fahren, Projektaufbau
Finn: Karte erstellen, Controller programmieren                       -->  Karte, Kommunikation
Felix: guard und guest Node, Testen                                   -->  Kommunikation, Testen
Simon: goalPose1-3 Nodes, Testen                                      -->  Kommunikation, Testen
```
