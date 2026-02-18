# Firebase Database Structure

## ภาพรวมโครงสร้าง

```
firebase-database/
├── devices/
│   └── {device_id}/
│       ├── name
│       ├── call_status
│       ├── response
│       ├── orders
│       ├── last_seen
│       └── is_online
└── call_logs/
    └── {log_id}/
        ├── device_id
        ├── device_name
        ├── orders
        ├── action
        └── timestamp
```

---

## 📱 Devices Node

### **`name`**

- **Type:** `string`
- **Description:** ชื่อของอุปกรณ์ Pager
- **ค่าที่เป็นไปได้:**
  - ชื่อใดก็ได้ที่กำหนด เช่น `"Device 1"`, `"Device 2"`, `"Pager A"`

---

### **`call_status`**

- **Type:** `string`
- **Description:** สถานะการเรียกปัจจุบันของอุปกรณ์
- **ค่าที่เป็นไปได้:**
  - `"idle"` - อุปกรณ์พร้อมใช้งาน ไม่มีการเรียก
  - `"calling"` - กำลังทำการเรียกอุปกรณ์

---

### **`response`**

- **Type:** `string`
- **Description:** การตอบสนองของอุปกรณ์เมื่อได้รับการเรียก
- **ค่าที่เป็นไปได้:**
  - `"stopped"` - อุปกรณ์หยุดทำงาน / ไม่มีการตอบสนอง
  - `"ringing"` - อุปกรณ์กำลังดัง/สั่น ตอบสนองการเรียกแล้ว

---

### **`orders`**

- **Type:** `object | null`
- **Description:** รายการอาหาร/เครื่องดื่มที่เตรียมไว้สำหรับลูกค้า
- **โครงสร้าง:**
  ```json
  {
    "order_1": "Americano",
    "order_2": "Latte",
    "order_3": "Croissant"
  }
  ```
- **ค่าที่เป็นไปได้:**
  - `null` - ไม่มี order
  - `object` - มีรายการ order โดย key เป็น `order_1`, `order_2`, ... และ value เป็นชื่อเมนู
- **เมนูที่เป็นไปได้:** (จากระบบ POS)
  - **Coffee:** Americano, Latte, Cappuccino, Espresso, Mocha, Macchiato
  - **Tea:** Thai Tea, Green Tea, Oolong Tea, Lemon Tea, Matcha Latte, Chai Tea
  - **Blend:** Smoothie, Frappe, Milkshake, Juice, Cocoa, Soda
  - **Food:** Croissant, Cake, Waffle, Toast, Sandwich, Cookie
  - **Custom:** ข้อความใดก็ได้ที่ผู้ใช้ป้อนเอง

---

### **`last_seen`**

- **Type:** `number` (timestamp)
- **Description:** เวลาล่าสุดที่อุปกรณ์ส่งสัญญาณมายัง Firebase
- **รูปแบบ:** Unix timestamp (milliseconds)
- **ตัวอย่าง:** `1739789222000` (หมายถึง Thu Feb 17 2026 14:07:02 GMT+0700)
- **การใช้งาน:**
  - ระบบจะถือว่าอุปกรณ์ **online** ถ้า `Date.now() - last_seen < 30000` (น้อยกว่า 30 วินาที)
  - ระบบจะถือว่าอุปกรณ์ **offline** ถ้าเกิน 30 วินาที

---

### **`is_online`**

- **Type:** `boolean`
- **Description:** สถานะออนไลน์ของอุปกรณ์ (ถูกกำหนดโดย ESP32)
- **ค่าที่เป็นไปได้:**
  - `true` - อุปกรณ์ออนไลน์
  - `false` - อุปกรณ์ออฟไลน์
- **หมายเหตุ:** ใน web app จะใช้ `last_seen` ในการตรวจสอบสถานะแทน

---

## 📋 Call Logs Node

### **`device_id`**

- **Type:** `string`
- **Description:** ID ของอุปกรณ์ที่ถูกเรียก
- **ตัวอย่าง:** `"device_1"`, `"device_2"`

---

### **`device_name`**

- **Type:** `string`
- **Description:** ชื่อของอุปกรณ์ที่ถูกเรียก
- **ตัวอย่าง:** `"Device 1"`, `"Pager A"`

---

### **`orders`**

- **Type:** `object`
- **Description:** รายการ order ที่ถูกเรียก ณ เวลานั้น
- **โครงสร้างเหมือนกับ `devices/{device_id}/orders`**

---

### **`action`**

- **Type:** `string`
- **Description:** การกระทำที่เกิดขึ้น
- **ค่าที่เป็นไปได้:**
  - `"completed"` - เรียกลูกค้าสำเร็จ ลูกค้ารับของแล้ว

---

### **`timestamp`**

- **Type:** `number | object`
- **Description:** เวลาที่บันทึก log
- **รูปแบบ:**
  - `serverTimestamp()` จาก Firebase (จะถูกแปลงเป็น Unix timestamp)
  - ตัวอย่าง: `1739789222000`

---

## 🔄 State Flow Diagram

```
┌─────────┐
│  IDLE   │ (call_status: "idle", response: "stopped")
└────┬────┘
     │
     │ กดปุ่ม CALL
     ▼
┌──────────────┐
│  CALLING     │ (call_status: "calling", response: "stopped")
│ (Connecting) │
└──────┬───────┘
       │
       │ ESP32 ตอบสนอง (ภายใน 5 วิ)
       ▼
┌──────────────┐
│   RINGING    │ (call_status: "calling", response: "ringing")
│  (อุปกรณ์ดัง)  │
└──────┬───────┘
       │
       │ กดปุ่ม STOP
       ▼
┌─────────────┐
│  COMPLETED  │ → บันทึกใน call_logs
└──────┬──────┘
       │
       │ ล้าง orders
       ▼
┌─────────┐
│  IDLE   │
└─────────┘
```

---

## ⚠️ Edge Cases

### 1. **Connection Timeout**

- ถ้า `call_status = "calling"` แต่ `response` ยังเป็น `"stopped"` เกิน 5 วินาที
- ระบบจะ reset กลับเป็น `idle` อัตโนมัติ
- แสดงข้อความเตือน "Connection timeout"

### 2. **Offline Device**

- ถ้า `Date.now() - last_seen > 30000` (เกิน 30 วินาที)
- ปุ่ม CALL จะถูก disable
- แสดงสถานะ "Offline"

### 3. **Clear Orders**

- เมื่อกดปุ่ม "Clear Orders" จะตั้งค่า `orders = null`
- ไม่มีการบันทึก log

### 4. **Auto Clear on Stop**

- เมื่อกดปุ่ม STOP จะทำการ:
  1. บันทึก log พร้อม orders
  2. ล้าง orders (`orders = null`)
  3. reset status เป็น idle

---

## 📊 Example Data

```json
{
  "devices": {
    "device_1": {
      "name": "Pager A",
      "call_status": "calling",
      "response": "ringing",
      "orders": {
        "order_1": "Americano",
        "order_2": "Latte",
        "order_3": "Croissant"
      },
      "last_seen": 1739789222000,
      "is_online": true
    },
    "device_2": {
      "name": "Pager B",
      "call_status": "idle",
      "response": "stopped",
      "orders": null,
      "last_seen": 1739789182000,
      "is_online": true
    }
  },
  "call_logs": {
    "-NxYz123abc": {
      "device_id": "device_1",
      "device_name": "Pager A",
      "orders": {
        "order_1": "Thai Tea",
        "order_2": "Cake"
      },
      "action": "completed",
      "timestamp": 1739789100000
    }
  }
}
```
