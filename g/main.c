/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:41 by valmoral          #+#    #+#             */
/*   Updated: 2026/11/09 17:07:07 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	parse_params(t_params *p, char **argv)
{
	p->number_of_coders = atoi(argv[1]);
	p->time_to_burnout = atoi(argv[2]);
	p->time_to_compile = atoi(argv[3]);
	p->time_to_debug = atoi(argv[4]);
	p->time_to_refactor = atoi(argv[5]);
	p->number_of_compiles_required = atoi(argv[6]);
	p->dongle_cooldown = atoi(argv[7]);
	if (strcmp(argv[8], "edf") == 0)
		p->scheduler = EDF;
	else if (strcmp(argv[8], "fifo") == 0)
		p->scheduler = FIFO;
	else
		return (1);
	if (p->number_of_coders <= 0 || p->time_to_burnout <= 0
		|| p->time_to_compile <= 0 || p->time_to_debug <= 0
		|| p->time_to_refactor <= 0 || p->dongle_cooldown < 0
		|| p->number_of_compiles_required <= 0)
		return (1);
	return (0);
}

static int	init_data(t_data *data)
{
	int	i;

	pthread_mutex_init(&data->print_mutex, NULL);
	pthread_mutex_init(&data->stop_mutex, NULL);
	data->stop_flag = 0;
	data->dongles = malloc(data->params.number_of_coders * sizeof(t_dongle));
	data->coders = malloc(data->params.number_of_coders * sizeof(t_coder));
	if (!data->dongles || !data->coders)
		return (1);
	i = -1;
	while (++i < data->params.number_of_coders)
	{
		data->dongles[i].id = i + 1;
		data->dongles[i].status = STATUS_AVAILABLE;
		data->dongles[i].last_release_time = 0;
		data->dongles[i].heap.max_size = data->params.number_of_coders;
		data->dongles[i].heap.size = 0;
		data->dongles[i].heap.requests = malloc(
				data->params.number_of_coders * sizeof(t_request));
		pthread_mutex_init(&data->dongles[i].mutex, NULL);
		pthread_cond_init(&data->dongles[i].cond, NULL);
		data->coders[i].id = i + 1;
		data->coders[i].params = &data->params;
		data->coders[i].left_dongle = &data->dongles[i];
		data->coders[i].right_dongle = &data->dongles[
			(i + 1) % data->params.number_of_coders];
		data->coders[i].compile_counter = 0;
		data->coders[i].print_mutex = &data->print_mutex;
		data->coders[i].stop_flag = &data->stop_flag;
		data->coders[i].stop_mutex = &data->stop_mutex;
		pthread_mutex_init(&data->coders[i].mutex, NULL);
	}
	return (0);
}

static void	clean_data(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->params.number_of_coders)
	{
		pthread_mutex_destroy(&data->coders[i].mutex);
		pthread_mutex_destroy(&data->dongles[i].mutex);
		pthread_cond_destroy(&data->dongles[i].cond);
		free(data->dongles[i].heap.requests);
		i++;
	}
	pthread_mutex_destroy(&data->print_mutex);
	pthread_mutex_destroy(&data->stop_mutex);
	free(data->dongles);
	free(data->coders);
}

int	main(int argc, char **argv)
{
	t_data		data;
	pthread_t	monitor;
	pthread_t	*threads;
	int			i;

	if (argc != 9 || parse_params(&data.params, argv) == 1
		|| init_data(&data) == 1)
	{
		if (argc != 9)
			printf("Error: 9 arguments needed.\n");
		if (parse_params(&data.params, argv) == 1)
			printf("Error: Invalid arguments.\n");
		if (init_data(&data) == 1)
			printf("Error: Initialization failed.\n");
		return (1);
	}
	threads = malloc(data.params.number_of_coders * sizeof(pthread_t));
	if (!threads)
		return (1);
	data.params.start_time = get_time();
	i = -1;
	while (++i < data.params.number_of_coders)
		data.coders[i].last_compile_start = data.params.start_time;
	if (pthread_create(&monitor, NULL, monitor_routine, &data) != 0)
		return (1);
	i = -1;
	while (++i < data.params.number_of_coders)
		if (pthread_create(&threads[i],
				NULL, coder_routine, &data.coders[i]) != 0)
			return (1);
	pthread_join(monitor, NULL);
	i = -1;
	while (++i < data.params.number_of_coders)
		pthread_join(threads[i], NULL);
	clean_data(&data);
	free(threads);
	return (0);
}
