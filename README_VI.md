# DUKE NEURO X4 — JUCE 8 / C++17

Dự án VST3 instrument mới, giao diện Dark / Neon Green, lấy cảm hứng bố cục từ ảnh tham chiếu. Mã nguồn được viết mới; ZIP Duke VST 0.5.0 người dùng cung cấp chỉ chứa binary VST3 và README, không chứa source C++.

## Build Windows x64
1. Cài Git và CMake 3.22+; dùng Visual Studio 2022 với workload Desktop development with C++.
2. Mở terminal tại thư mục dự án.
3. Chạy `cmake -S . -B build -A x64`.
4. Chạy `cmake --build build --config Release --target DukeNeuroX4_VST3`.
5. Plugin nằm trong `build/DukeNeuroX4_artefacts/Release/VST3/`.

GitHub Actions: push lên GitHub hoặc chọn Actions → Build DUKE NEURO X4 (Windows x64) → Run workflow. Chỉ phát hành binary sau khi workflow xanh và kiểm thử trong DAW.

## Các module đã được nối DSP trong bản nền
- Arpa-X4: Up, Down, Up/Down, Random, Octave, tempo host/fallback, gate và octave range; tạo MIDI note events và tiếng synth nội bộ.
- NeuroField: LFO, envelope amount và modulation tới biên độ/âm sắc; giao diện hiện có sơ đồ minh họa tuyến điều chế.
- Driftcore: chuyển động drift chậm, biến thiên âm sắc.
- ModCurve: shaping phi tuyến từ LFO.
- Gate Loop: gate pattern cơ bản, độ dài bước và swing parameter được lưu.
- BitMorph: bit-depth crush, mix; sample-rate control được khai báo.
- Filter cutoff/resonance; trạng thái APVTS được lưu/khôi phục.

## Lưu ý kỹ thuật / kiểm thử bắt buộc
Đây là bản nền source code, chưa được xác nhận build hoặc test trong FL Studio/Cubase trên Windows tại môi trường này. Các điều khiển Swing và Sample Rate Reduction cần hoàn thiện thuật toán theo yêu cầu sản phẩm; ma trận modulation hiện là tuyến DSP cố định, chưa có routing matrix người dùng tự nối. Gate pattern đang là pattern nền. Trước phát hành cần chạy GitHub Actions, VST3 validator, kiểm thử MIDI note lifecycle/polyphony, automation, preset recall, CPU và audio dropout trong DAW.

## Giai đoạn 1 – Arpa-X4 (bản triển khai đầu tiên)
- Chế độ Up, Down, Up/Down, Random và Octave.
- Tempo lấy từ host khi host cung cấp BPM; nếu không có thì dùng Tempo nội bộ.
- Chia nhịp đồng bộ: 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32.
- Gate điều khiển độ dài Note On theo phần trăm mỗi bước; Note Off được phát riêng.
- MIDI note input được dùng làm tập nốt điều khiển; các MIDI message không phải Note được chuyển tiếp.
- Trạng thái tham số được lưu/khôi phục qua AudioProcessorValueTreeState.

Lưu ý: đây là bản source triển khai Giai đoạn 1 để tiếp tục build và kiểm thử trong DAW. Cần xác nhận compile trên Windows/Visual Studio và kiểm thử MIDI timing trong FL Studio trước khi phát hành.
