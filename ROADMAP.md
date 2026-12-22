# ROADMAP — Dự án GTA 5 iOS "Chương 2" (Life-Sim RP)

Mục tiêu: Giữ ổn định **45 FPS (22,2 ms/frame)**, ngân sách RAM an toàn **≤ 4,0 GB** (thiết bị `iPhone16,2` được OS cấp `6656 MB`), tối đa **700 thực thể động** (`< 200` props/file Spooner `.xml`), không ảnh hưởng `vietnamese_translation.rpf`.

## Tiến độ Phase
- [/] **Phase 0 — Bộ khung lõi (Foundation):** `core_state.h`, `save_system.h` (`GTAV_Chuong2_Save.ini`), `streamer.h`, `ui_input.h`, backup `v0.0`.
- [ ] **Phase 1 — Phòng 1 (Thượng lưu & Tận hưởng):** `apartments.h`, `lifestyle.h` (kế thừa `SPA II` + `dp_remake`, đổi nội thất, ban công cà phê/whisky/hút cần).
- [ ] **Phase 2 — Phòng 2 (Siêu xe & Giải trí):** `garage_cars.h` (10 siêu xe độ — Franklin), `nightlife_bar.h` (quán bar, rạp chiếu phim, Car Meet đêm).
- [ ] **Phase 3 — Phòng 3 (Đế chế sa mạc):** `weed_rp.h` (Trevor — trồng → thu hoạch → chế biến → đóng gói → giao hàng Sandy Shores).
- [ ] **Phase 4 — Đời sống thường nhật:** `needs_jobs.h` (đói/khát, xăng xe, việc làm thêm, thuê trọ bình dân).
- [ ] **Phase 5 — Chương 2 Ngoại truyện:** `chapter2.h` (du thuyền ngoài khơi, mở rộng Cayo Perico / sòng bạc Diamond phù hợp RAM).

## Cổng nghiệm thu bắt buộc (Definition of Done)
- [ ] Build GitHub Actions xanh, không phụ thuộc `.dll` / `.NET`.
- [ ] Ổn định **45 FPS** tại đúng zone vừa thi công.
- [ ] Stress test vào/ra zone **3 lần liên tiếp**: RAM không tăng dần vô hạn.
- [ ] Lưu → thoát hẳn app → vào lại: giữ đúng 100% trạng thái trong `GTAV_Chuong2_Save.ini`.
- [ ] Không mất Việt hóa (`vietnamese_translation.rpf`), không lỗi mới trong `posthook.log`.
