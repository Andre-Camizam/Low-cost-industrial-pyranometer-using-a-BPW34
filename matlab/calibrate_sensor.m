%% Calibración: ajustar el sensor propio a la referencia (Modbus)
clear; clc; close all;

carpetaScript = fileparts(mfilename('fullpath'));
carpetaData   = fullfile(carpetaScript, '..', 'data');

archivoRef = fullfile(carpetaData, 'modbus-radiacion3-2026-12-15T12-32-16.csv');   % <-- cambia al de tu nueva prueba
archivoSen = fullfile(carpetaData, 'datos_radiacion_prueba5.csv');                 % <-- CSV de MATLAB (formato v4.1)
desfase_s  = 0;   % si el reloj de la referencia va adelantado/atrasado respecto al PC, ajústalo (s)

assert(isfile(archivoRef), 'No se encontró: %s', archivoRef);
assert(isfile(archivoSen), 'No se encontró: %s', archivoSen);

%% Leer datos
opt = detectImportOptions(archivoRef);
opt = setvartype(opt,'timestamp','datetime');
opt = setvaropts(opt,'timestamp','InputFormat','yyyy-MM-dd HH:mm:ss.SSS');
ref = readtable(archivoRef,opt);
t_ref = ref.timestamp;  G_ref = ref{:,7};          % Addr 5

opt2 = detectImportOptions(archivoSen);
opt2 = setvartype(opt2,'tiempo','datetime');
opt2 = setvaropts(opt2,'tiempo','InputFormat','yyyy-MM-dd HH:mm:ss.SSS');
sen = readtable(archivoSen,opt2);
t_sen = sen.tiempo + seconds(desfase_s);
G_sen = sen.G_comp;                                % lineal + compensación, SIN calibrar
okEst = (sen.Est_G == 0);                          % solo datos sin falla ni saturación

%% Alinear en el tiempo: interpolar la referencia en los instantes del sensor
[t_ref,iu] = unique(t_ref);  G_ref = G_ref(iu);
G_ref_i = interp1(t_ref, G_ref, t_sen, 'linear', NaN);

%% Quitar NaN y puntos con falla
ok = ~isnan(G_ref_i) & okEst;
x = G_sen(ok);        % lo que mide tu sensor (G_comp)
y = G_ref_i(ok);      % lo que debería medir
if numel(x) < 10
    error('Muy pocos datos validos (%d). Revisa los archivos y el desfase.', numel(x));
end

%% Ajuste:  G_cal = a*G_comp + b
p = polyfit(x, y, 1);
a = p(1);  b = p(2);
G_cal = a*G_sen + b;
G_cal(~okEst) = NaN;                               % datos con falla -> no se grafican

%% Errores
res  = y - (a*x + b);
RMSE = sqrt(mean(res.^2));
R2   = 1 - sum(res.^2)/sum((y-mean(y)).^2);

%% Resultado: pegar en el codigo del transmisor
fprintf('\n=========== RESULTADO DE LA CALIBRACION ===========\n');
fprintf('G_cal = %.4f * G_comp + (%.3f)\n', a, b);
fprintf('RMSE = %.1f W/m^2   R^2 = %.4f   (%d puntos)\n', RMSE, R2, numel(x));
fprintf('Rango de datos usado: %.0f a %.0f W/m^2 (G_comp)\n\n', min(x), max(x));
fprintf('// ---- Pegar en el TX ----\n');
fprintf('// RMSE = %.1f W/m2, R2 = %.3f. Valida hasta ~%.0f W/m2.\n', RMSE, R2, floor(max(x)/50)*50);
fprintf('#define CAL_A          %.4ff\n', a);
fprintf('#define CAL_B          (%.3ff)\n', b);
fprintf('===================================================\n\n');

%% Gráfica 1: dispersión y recta de ajuste
figure('Color','w');
plot(x, y, '.', 'MarkerSize', 4); hold on;
xx = linspace(0, max(x), 100);
plot(xx, a*xx+b, 'r', 'LineWidth', 2);
grid on; xlabel('Sensor propio, G\_comp (W/m^2)'); ylabel('Referencia (W/m^2)');
title(sprintf('y = %.4f x + %.2f   (R^2 = %.3f)', a, b, R2));

%% Gráfica 2: en el tiempo
figure('Color','w','Position',[100 100 1100 450]);
plot(t_ref, G_ref, 'Color',[0 0.45 0.74], 'LineWidth',1.2); hold on;
plot(t_sen, G_sen, '--', 'Color',[0.6 0.6 0.6], 'LineWidth',1);
plot(t_sen, G_cal, 'Color',[0.85 0.33 0.10], 'LineWidth',1.2);
grid on; xtickformat('HH:mm');
xlabel(['Hora (' char(t_sen(1),'dd-MMM-yyyy') ')']); ylabel('Irradiancia (W/m^2)');
legend('Referencia (Modbus)','Sensor sin calibrar','Sensor calibrado','Location','northwest');