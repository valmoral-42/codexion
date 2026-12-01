/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:41 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/01 18:58:55 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	init_node(t_data *data, int i)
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
	pthread_mutex_init(&data->coders[i].coder_mutex, NULL);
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
		init_node(data, i);
	return (0);
}

int	main(int argc, char **argv)
{
	t_data	data;

	if (argc != 9)
	{
		printf("Error: 9 arguments needed!\n");
		if (argv[1] && (!(strcmp(argv[1], "usage")) || !(strcmp(argv[1], "-h"))
				|| !(strcmp(argv[1], "help")) || !(strcmp(argv[1], "wtf"))))
			printf("Usage: ./codexion [number_of_coders] [time_to_burnout] "
				"[time_to_compile] [time_to_debug] [time_to_refactor] "
				"[number_of_compiles] [dongle_cooldown] [scheduler]\n");
		return (1);
	}
	if (parse_params(&data.params, argv) == 1)
		return (1);
	if (init_data(&data) == 1)
		return (1);
	run_simulation(&data);
	clean_data(&data);
	return (0);
}
