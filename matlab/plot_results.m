%% Graficar irradiancia (W/m^2): referencia (Modbus) vs sensor propio
clear; clc; close all;

carpetaScript = fileparts(mfilename('fullpath'));
carpetaData   = fullfile(carpetaScript, '..', 'data');

archivoRef = fullfile(carpetaData, 'modbus-radiacion3-2026-12-15T12-32-16.csv');   % <-- cambia al de tu nueva prueba
archivoSen = fullfile(carpetaData, 'datos_radiacion_prueba5.csv');                 % <-- CSV de MATLAB (formato v4.1)

assert(isfile(archivoRef), 'No se encontró: %s', archivoRef);
assert(isfile(archivoSen), 'No se encontró: %s', archivoSen);

%% Referencia (Modbus): la irradiancia está en el registro "Addr 5"
opt = detectImportOptions(archivoRef);
opt = setvartype(opt, 'timestamp', 'datetime');
opt = setvaropts(opt, 'timestamp', 'InputFormat', 'yyyy-MM-dd HH:mm:ss.SSS');
ref = readtable(archivoRef, opt);
t_ref = ref.timestamp;
G_ref = ref.('Addr5');                           % W/m^2

%% Sensor propio
opt2 = detectImportOptions(archivoSen);
opt2 = setvartype(opt2, 'tiempo', 'datetime');
opt2 = setvaropts(opt2, 'tiempo', 'InputFormat', 'yyyy-MM-dd HH:mm:ss.SSS');
sen = readtable(archivoSen, opt2);
t_sen = sen.tiempo;

falla  = (sen.Est_G == 1 | sen.Est_G == 2);      % sin señal o saturado
G_cal  = sen.G_cal;   G_cal(falla)  = NaN;       % calibrada (la del equipo y del 4-20 mA)
G_comp = sen.G_comp;  G_comp(falla) = NaN;       % lineal + compensación, sin calibrar

%% Gráfica
figure('Color','w','Position',[100 100 1100 450]);
plot(t_ref, G_ref, 'Color',[0.00 0.45 0.74], 'LineWidth',1.2); hold on;
plot(t_sen, G_comp, '--', 'Color',[0.6 0.6 0.6], 'LineWidth',1);
plot(t_sen, G_cal, 'Color',[0.85 0.33 0.10], 'LineWidth',1.2);
grid on; box on; xtickformat('HH:mm');
xlabel(['Hora (' char(t_sen(1),'dd-MMM-yyyy') ')']);
ylabel('Irradiancia (W/m^2)');
legend('Referencia (Modbus)', 'Sensor sin calibrar (G\_comp)', 'Sensor calibrado (G\_cal)', ...
    'Location','northwest');
title('Irradiancia: referencia vs sensor propio');

%% Error del sensor calibrado contra la referencia
[t_u, iu] = unique(t_ref);
G_ref_i = interp1(t_u, G_ref(iu), t_sen, 'linear', NaN);
ok  = ~isnan(G_ref_i) & ~isnan(G_cal);
res = G_ref_i(ok) - G_cal(ok);
RMSE = sqrt(mean(res.^2));
R2   = 1 - sum(res.^2) / sum((G_ref_i(ok) - mean(G_ref_i(ok))).^2);
fprintf('Sensor calibrado vs referencia: RMSE = %.1f W/m^2, R^2 = %.4f (%d puntos)\n', RMSE, R2, nnz(ok));