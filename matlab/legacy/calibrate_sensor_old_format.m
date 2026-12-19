%% Calibracion del piranometro: sensor propio vs referencia Modbus (15/12/2026)
clear; clc; close all;

% Carpeta donde está este script (pyranometer-bpw34\matlab)
carpetaScript = fileparts(mfilename('fullpath'));

% Carpeta de datos (pyranometer-bpw34\data)
carpetaData = fullfile(carpetaScript, '..', '..', 'data');

% Llamar los archivos que se van a usar
archSen = fullfile(carpetaData, 'datos_radiacion_prueba.csv');
archRef = fullfile(carpetaData, 'modbus-radiacion3-2026-12-15T12-32-16.csv');

% Verificar que existan
assert(isfile(archSen), 'No se encontró: %s', archSen);
assert(isfile(archRef), 'No se encontró: %s', archRef);

%% 1) Leer sensor (columnas: tiempo, n, G_Wm2, ..., Estado)
o = detectImportOptions(archSen, 'VariableNamingRule', 'preserve');
o = setvartype(o, 1, 'string');                      % tiempo como texto
sen = readtable(archSen, o);
tSen = datetime(sen{:,1}, 'InputFormat', 'yyyy-MM-dd HH:mm:ss.SSS');
Gsen = sen.G_Wm2;                                    % lineal + compensacion, SIN calibrar
okEst = (sen.Estado == 64);                          % estado normal

%% 2) Leer referencia (timestamp + Addr 0..14); la irradiancia es Addr 6 = columna 8
o = detectImportOptions(archRef, 'VariableNamingRule', 'preserve');
o = setvartype(o, 1, 'string');
ref = readtable(archRef, o);
tRef = datetime(ref{:,1}, 'InputFormat', 'yyyy-MM-dd HH:mm:ss.SSS');
Gref = double(ref{:,8});                             % Addr 6

%% 3) Desfase de reloj: probar de -6 a +6 s y quedarse con el de menor error
t0   = tRef(1);
sRef = seconds(tRef - t0);
sSen = seconds(tSen - t0);
lags = -6:0.25:6;
rm   = nan(size(lags));
for k = 1:numel(lags)
    r  = interp1(sRef, Gref, sSen + lags(k), 'linear', NaN);
    ok = okEst & ~isnan(r);
    p  = polyfit(Gsen(ok), r(ok), 1);
    rm(k) = sqrt(mean((polyval(p, Gsen(ok)) - r(ok)).^2));
end
[~, ik] = min(rm);
lag = lags(ik);
fprintf('Desfase de reloj: %.2f s\n', lag);

%% 4) Emparejar y ajustar  G_ref = A*G_sen + B
Gr = interp1(sRef, Gref, sSen + lag, 'linear', NaN);
ok = okEst & ~isnan(Gr);
G  = Gsen(ok);  R = Gr(ok);  T = tSen(ok);
fprintf('Pares usados: %d\n', numel(G));

p = polyfit(G, R, 1);
A = p(1);  B = p(2);
Gcal = A*G + B;
Gcal(Gcal < 0) = 0;

rmse = @(x,y) sqrt(mean((x-y).^2));
r2   = @(x,y) 1 - sum((x-y).^2)/sum((y-mean(y)).^2);
fprintf('\n--- Resultado ---\n');
fprintf('Sin calibrar : RMSE = %.2f  sesgo = %+.2f W/m2\n', rmse(G,R), mean(G-R));
fprintf('Calibrado    : RMSE = %.2f  sesgo = %+.2f  R2 = %.4f\n', rmse(Gcal,R), mean(Gcal-R), r2(Gcal,R));
fprintf('\nG_cal = %.4f * G_comp + (%.2f)\n', A, B);
fprintf('Para el receptor:  #define CAL_RX_A %.4ff   #define CAL_RX_B (%.2ff)\n', A, B);

%% 5) Error por tramos de irradiancia (segun la referencia)
edges = [0 100 150 200 300 500 1000];
fprintf('\nTramo ref    n      sesgo   RMSE\n');
for i = 1:numel(edges)-1
    m = R >= edges(i) & R < edges(i+1);
    if nnz(m) < 5, continue; end
    fprintf('%4d-%4d %6d  %+7.2f  %6.2f\n', edges(i), edges(i+1), nnz(m), ...
        mean(Gcal(m)-R(m)), rmse(Gcal(m), R(m)));
end

%% 6) Graficas
figure('Color','w','Position',[80 80 1200 650]);
plot(tRef, Gref, 'LineWidth', 1.1); hold on;
plot(T, Gcal, 'LineWidth', 1.1);
grid on; ylabel('Irradiancia (W/m^2)'); xlabel('Hora');
legend('Referencia (Modbus)', 'Sensor propio calibrado', 'Location', 'northwest');
title(sprintf('Calibracion  G = %.4f*G_{comp} %+.2f   (RMSE %.1f W/m^2)', A, B, rmse(Gcal,R)));

figure('Color','w');
scatter(R, Gcal, 4, 'filled', 'MarkerFaceAlpha', 0.25); hold on;
plot([0 900], [0 900], 'k--'); grid on; axis equal; xlim([0 900]); ylim([0 900]);
xlabel('Referencia (W/m^2)'); ylabel('Sensor calibrado (W/m^2)');
title('Sensor vs referencia');

figure('Color','w');
plot(R, Gcal - R, '.', 'MarkerSize', 3); yline(0, 'k--'); grid on;
xlabel('Referencia (W/m^2)'); ylabel('Error (W/m^2)'); title('Error vs irradiancia');