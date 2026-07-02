# SMAT Fluid — Smart Intravenous Monitoring System

Research prototype for **Remera Rukoma Hospital**, Rwanda.  
Monitors IV fluid levels in real time using IoT sensors, sends SMS/app alerts, and enables task delegation for bag changes.

## Project Structure

```
smat-fluid/
├── smat_fluid_bn/          # Backend (Node.js + Express + MongoDB)
├── smat_fluid_fn/          # Frontend (React + Vite + Tailwind)
├── firmware/               # ESP32 IoT device firmware (Arduino)
└── LICENSE
```

## Features

| Feature | Description |
|---------|-------------|
| **Real-time IV monitoring** | Track fluid level %, flow rate, air bubble detection |
| **Wireless alerts** | In-app notifications (Socket.IO) + SMS via Twilio |
| **Task delegation** | Nurses request bag changes; support staff accept & complete |
| **Offline capability** | Local buzzer + EEPROM storage on ESP32; sync when online |
| **Analytics dashboard** | Patient safety, staff efficiency, task coordination metrics |
| **Role-based access** | Doctor, Nurse, Support Staff, Admin |

## Quick Start

### Prerequisites

- Node.js 18+
- MongoDB (local or Atlas)
- (Optional) Twilio account for SMS alerts

### 1. Backend

```bash
cd smat_fluid_bn
cp .env.example .env
# Edit .env with your MongoDB URI and JWT secret
npm install
npm run dev
```

Server runs at `http://localhost:8080`

### 2. Frontend

```bash
cd smat_fluid_fn
npm install
npm run dev
```

App runs at `http://localhost:3000`

### 3. IoT Device (ESP32)

1. Open `firmware/smat_fluid_esp32/smat_fluid_esp32.ino` in Arduino IDE
2. Install libraries: `ArduinoJson`, `Preferences` (built-in)
3. Set WiFi credentials, server URL, and `DEVICE_ID`
4. Upload to ESP32
5. Register the same `deviceId` when creating an IV monitor in the app

## Environment Variables

### Backend (`smat_fluid_bn/.env`)

| Variable | Description |
|----------|-------------|
| `MONGO_URI` | MongoDB connection string |
| `JWT_SECRET` | Secret for JWT tokens |
| `PORT` | Server port (default: 8080) |
| `CLIENT_URL` | Frontend URL for CORS/Socket.IO |
| `TWILIO_*` | Twilio credentials (optional) |
| `DEVICE_API_KEY` | API key for IoT devices |

### Frontend (`smat_fluid_fn/.env`)

| Variable | Description |
|----------|-------------|
| `VITE_API_URL` | Backend API URL |
| `VITE_SOCKET_URL` | Socket.IO server URL |

## API Endpoints

| Method | Endpoint | Description |
|--------|----------|-------------|
| POST | `/api/auth/register` | Register staff |
| POST | `/api/auth/login` | Login |
| GET | `/api/patients` | List patients |
| GET/POST | `/api/iv-monitors` | Manage IV monitors |
| POST | `/api/iv-monitors/device/:deviceId/reading` | IoT sensor reading |
| POST | `/api/iv-monitors/:id/request-change` | Request bag change |
| GET/POST | `/api/tasks` | Task delegation |
| PUT | `/api/tasks/:id/accept` | Accept task (support staff) |
| PUT | `/api/tasks/:id/complete` | Complete task |
| GET | `/api/analytics/dashboard` | Dashboard metrics |
| GET | `/api/alerts/active` | Active alerts |

## User Roles

- **Nurse / Doctor** — Manage patients, monitors, request bag changes
- **Support Staff** — Accept and complete IV bag change tasks
- **Admin** — Full access, user management

## Research Context

This system addresses critical patient safety gaps in resource-limited settings:

- Reduces manual IV monitoring workload
- Prevents air embolism and fluid overload through automated alerts
- Enables task coordination between clinical and support staff
- Functions offline with local buzzer alerts and EEPROM data storage

## License

MIT
